#include "app/devices/TrikeConsole.h"
#include "common/constants.h"
#include "common/t9.h"
#include "common/util.hpp"
#include "tas/tas.h"
#include "trike/Computer.h"
#include "trike/Debugger.h"
#include "trike/Device.h"

#include <array>
#include <cassert>
#include <string>

// Werror=unused_parameter complains with asserts in release builds, use mighty macro magic
#ifdef NDEBUG
#define ASSERT(x) do { (void)sizeof(x);} while (0)
#else
#define ASSERT(x) assert(x)
#endif

int main()
{
    // write a small program to be loaded at $000000
    // just sets up interrupt handlers and then infinite loops
    std::string test_code;
    // first define some constants
    // get location of middle of jump table (for interrupt offsets)
    test_code += ".const JUMP_TABLE_MID $";
    test_code += std::string(constants::Addr::JUMP_TABLE_MID);
    test_code += ";";
    // get address of console status tryte for device 1
    test_code += ".const CONSOLE_STATUS $";
    test_code += util::int_to_be_str(constants::Addr::DEVICE_STATUS + 1);
    test_code += ";";

    // interrupt numbers for device 1 read/write interrupts
    test_code += ".const DEV_1_TRIKE_READ_REQ_INTNUM (27*-10) - 12;";
    test_code += ".const DEV_1_TRIKE_WRITE_REQ_INTNUM (27*-11) - 12;";

    // using these interrupt numbers, define offsets for their handlers in the jump table
    test_code += ".const DEV_1_TRIKE_READ_INT_OFFSET JUMP_TABLE_MID + 2*DEV_1_TRIKE_READ_REQ_INTNUM;";
    test_code += ".const DEV_1_TRIKE_WRITE_INT_OFFSET JUMP_TABLE_MID + 2*DEV_1_TRIKE_WRITE_REQ_INTNUM;";

    test_code += ".const CONSOLE_BUFFER $";
    test_code += util::int_to_be_str(constants::Addr::DEVICE_BUFFERS + constants::Device::BUF_SIZE);
    test_code += ";";

    test_code += ".const WORK_BUFFER $0000MM;";

    // each interrupt increments an 9-trit value in memory
    int cin_tryte_addr = 19683 + 1;
    test_code += ".const CIN_TRYTE $";
    test_code += util::int_to_be_str(cin_tryte_addr);
    int cout_tryte_addr = 19683 + 2;
    test_code += "; .const COUT_TRYTE $";
    test_code += util::int_to_be_str(cout_tryte_addr);
    test_code += ";";

    // phew. now start actual code....
    int code_offset = 0;
    test_code += "main:\n";

    // first disable interrupts by setting CPU priority to maximum
    test_code += "PRI 13;";
    code_offset += 1;

    // then write interrupt handlers into jump table
    test_code += "SET A, console_in;";
    code_offset += 3;
    test_code += "SAVE A, DEV_1_TRIKE_READ_INT_OFFSET;";
    code_offset += 3;
    test_code += "SET A, console_out;";
    code_offset += 3;
    test_code += "SAVE A, DEV_1_TRIKE_WRITE_INT_OFFSET;";
    code_offset += 3;
    test_code += "ZERO A;";
    code_offset += 1;
    test_code += "PRI 0;";
    code_offset += 1;

    // then set up infinite loop
    int loop_addr = code_offset;
    test_code += "loop:\n";
    test_code += "JMP loop;\n";
    code_offset += 3;

    // now define cin interrupt - when we send input to trike through console,
    // this should get triggered
    test_code += "console_in:\n";
    int cin_interrupt_addr = code_offset;

    test_code += "PUSH B;";
    code_offset += 1;
    test_code += "PUSH C;";
    code_offset += 1;
    test_code += "PUSH DL;";
    code_offset += 1;
    test_code += "SET B, CONSOLE_BUFFER;";
    code_offset += 3;
    test_code += "SET C, WORK_BUFFER;";
    code_offset += 3;

    test_code += "console_in::loop:\n";
    //int cin_loop_addr = code_offset;

    // loop through console buffer until we find a zero
    test_code += "LOAD DL, B;";
    code_offset += 1;
    test_code += "SAVE DL, C;";
    code_offset += 1;
    test_code += "INC B;";
    code_offset += 1;
    test_code += "INC C;";
    code_offset += 1;
    test_code += "CPZ DL;";
    code_offset += 1;
    test_code += "JMP.Z console_in::end;";
    code_offset += 3;
    test_code += "JMP console_in::loop;";
    code_offset += 3;

    // set device flag so DeviceManager knows we're done reading
    test_code += "console_in::end:\n";

    test_code += "SET C, CONSOLE_STATUS;";
    code_offset += 3;
    test_code += "LOAD DL, C;";
    code_offset += 1;
    // set mid 3 trits in console status to TRIKE_READ_COMPLETE (13)
    test_code += "TMUL DL, $m0m;";
    code_offset += 2;
    test_code += "TADD DL, $0m0;";
    code_offset += 2;
    test_code += "SAVE DL, C;";
    code_offset += 1;

    // clean up and return from interrupt
    test_code += "POP DL;";
    code_offset += 1;
    test_code += "POP C;";
    code_offset += 1;
    test_code += "POP B;";
    code_offset += 1;
    test_code += "RFI;";
    code_offset += 1;


    test_code += "console_out:\n";
    int cout_interrupt_addr = code_offset;

    test_code += "PUSH B;";
    code_offset += 1;
    test_code += "PUSH C;";
    code_offset += 1;
    test_code += "PUSH DL;";
    code_offset += 1;
    test_code += "PUSH EL;";
    code_offset += 1;
    test_code += "SET B, WORK_BUFFER;";
    code_offset += 3;
    test_code += "SET C, CONSOLE_BUFFER;";
    code_offset += 3;
    test_code += "ZERO EL;";
    code_offset += 1;

    test_code += "console_out::loop:\n";
    //int cout_loop_addr = code_offset;

    // loop through work buffer until we find a zero
    test_code += "LOAD DL, B;";
    code_offset += 1;
    test_code += "CPZ DL;";
    code_offset += 1;
    test_code += "JMP.Z console_out::end_of_string;";
    code_offset += 3;
    test_code += "INC DL;"; // shift all chars up 1, a -> b, b -> c, etc
    code_offset += 1;
    test_code += "SAVE DL, C;";
    code_offset += 1;
    test_code += "SAVE EL, B;"; // zero out work buffer
    code_offset += 1;
    test_code += "INC B;";
    code_offset += 1;
    test_code += "INC C;";
    code_offset += 1;
    test_code += "JMP console_out::loop;";
    code_offset += 3;

    test_code += "console_out::end_of_string:\n";
    test_code += "SAVE DL, C;";
    code_offset += 1;
    
    // set device flag so DeviceManager knows we're done reading
    test_code += "console_out::end:\n";

    test_code += "SET C, CONSOLE_STATUS;";
    code_offset += 3;
    test_code += "LOAD DL, C;";
    code_offset += 1;
    // set mid 3 trits in console status to TRIKE_WRITE_COMPLETE (7)
    test_code += "TMUL DL, $m0m;";
    code_offset += 2;
    test_code += "TADD DL, $0g0;";
    code_offset += 2;
    test_code += "SAVE DL, C;";
    code_offset += 1;

    // clean up and return from interrupt
    test_code += "POP EL;";
    code_offset += 1;
    test_code += "POP DL;";
    code_offset += 1;
    test_code += "POP C;";
    code_offset += 1;
    test_code += "POP B;";
    code_offset += 1;
    test_code += "RFI;";
    code_offset += 1;

    // assemble test program relative to address $000000
    std::string prog = tas::tas(test_code, 0);

    // set up trike - connect console, load test program, and start in debug mode at $000000
    trike::Computer trike;
    TrikeConsole console;
    trike.connect_device(&console, 1);
    trike.load_program(prog, 0);
    trike.turn_on(0, true);

    ASSERT(trike.debugger.get_PC() == 0);

    // set some breakpoints
    trike.debugger.add_breakpoint(loop_addr);
    trike.debugger.add_breakpoint(cin_interrupt_addr);
    trike.debugger.add_breakpoint(cout_interrupt_addr);

    // step until we get to the loop breakpoint...
    bool breakpoint_hit = false;
    trike.debugger.start_loop(1'000'000, breakpoint_hit);
    ASSERT(breakpoint_hit);
    ASSERT(trike.debugger.get_PC() == loop_addr);
    // check interrupts were added to jump table successfully
    int cin_jtable_offset = constants::Addr::JUMP_TABLE_MID + 2 * ((27*-10) - 12);
    int cout_jtable_offset = constants::Addr::JUMP_TABLE_MID + 2 * ((27*-11) - 12);

    // jump table should point to our interrupt handlers
    std::array<t9, 2> cin_addr_trytes = util::int_to_trytes(cin_interrupt_addr);
    ASSERT(trike.debugger.memory()[cin_jtable_offset] == cin_addr_trytes[0]);
    ASSERT(trike.debugger.memory()[cin_jtable_offset + 1] == cin_addr_trytes[1]);

    std::array<t9, 2> cout_addr_trytes = util::int_to_trytes(cout_interrupt_addr);
    ASSERT(trike.debugger.memory()[cout_jtable_offset] == cout_addr_trytes[0]);
    ASSERT(trike.debugger.memory()[cout_jtable_offset + 1] == cout_addr_trytes[1]);

    // and priority should be 0
    // our device interrupts have a default priority of 6
    ASSERT(trike.debugger.get_priority() == 0);

    // add input to console and change device status
    console.write_input_to_buffer("abcdef");
    console.send_read_request();
    ASSERT(console.get_status() == constants::Device::Status::TRIKE_READ_REQ);

    // after enough ticks have passed, trike's DeviceManager should have ticked
    // and sent an interrupt to trike's CPU
    trike.debugger.disable_breakpoint(loop_addr);
    trike.debugger.start_loop(1'000'000, breakpoint_hit);
    // we should now be at the start of cin interrupt
    ASSERT(breakpoint_hit);
    ASSERT(trike.debugger.get_PC() == cin_interrupt_addr);

    // keep ticking - we should get back to the loop
    trike.debugger.enable_breakpoint(loop_addr);
    trike.debugger.start_loop(1'000'000, breakpoint_hit);
    ASSERT(breakpoint_hit);
    ASSERT(trike.debugger.get_PC() == loop_addr);

    // now we need to wait a little longer - DeviceManager should then pick up
    // "TRIKE_READ_COMPLETE" status in device status tryte (after a certain amount of ticks) and our console's
    // status should have updated to match
    trike.debugger.disable_breakpoint(loop_addr);
    trike.debugger.start_loop(1'000'000, breakpoint_hit);
    ASSERT(breakpoint_hit == false);
    ASSERT(console.get_status() == constants::Device::Status::TRIKE_READ_COMPLETE);

    // now try "output"
    std::string output;
    console.send_write_request();
    trike.debugger.start_loop(1'000'000, breakpoint_hit);
    // should now be at start of cout interrupt
    ASSERT(breakpoint_hit);
    ASSERT(trike.debugger.get_PC() == cout_interrupt_addr);

    // keep ticking - we should get back to the loop
    trike.debugger.enable_breakpoint(loop_addr);
    trike.debugger.start_loop(1'000'000, breakpoint_hit);
    ASSERT(breakpoint_hit);
    ASSERT(trike.debugger.get_PC() == loop_addr);

    // now we need to wait a little longer - DeviceManager should then pick up
    // "TRIKE_WRITE_COMPLETE" status in device status tryte, and our console's
    // status should have updated to match
    trike.debugger.disable_breakpoint(loop_addr);
    trike.debugger.start_loop(1'000'000, breakpoint_hit);
    ASSERT(console.get_status() == constants::Device::Status::TRIKE_WRITE_COMPLETE);
    console.read_output_from_buffer(output);
    ASSERT(output == "bcdefg");

}