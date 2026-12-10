# ANYCORE256

ANYCORE is an entity and scene management runtime.

## Platform

ANYCORE runs on Linux and Windows (x64).

- Linux: `./compile.sh` -> `build/anycore256.so`
- Windows: `./compile.sh windows` -> `build/anycore256.dll`, cross-compiled on Linux with mingw-w64
  (`x86_64-w64-mingw32-gcc`). The DLL needs only `KERNEL32.dll` and `msvcrt.dll`.

Every call into a module (`start`, `loop`, `clean`) runs on that module's own thread.

## License

GPLv2 with the ANYCORE linking exception: modules, games and applications that load or link ANYCORE may keep
their own license and stay closed source; changes to ANYCORE itself stay under the GPL. See `LICENSE`.
