../../../build/release/tas audio.tas data.tas draw.tas init.tas keyboard.tas logic.tas main.tas util.tas -o code.tri
../../../build/release/tas tilemap.tas -o tilemap.tri

../../../build/release/disk_writer code.tri tilemap.tri --diskmap diskmap.json --diskname welcome

../../../build/release/tas_disasm code.tri --addr 00DMMM -o code_disasm.txt