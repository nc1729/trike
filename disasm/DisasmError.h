#include <stdexcept>
#include <string>

namespace disasm
{
class DisasmError : public std::runtime_error
{
public:
    DisasmError(std::string const& err_msg) : std::runtime_error(err_msg.c_str()) {}
};
}
