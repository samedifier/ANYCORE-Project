# ANYCORE256

ANYCORE is an entity and scene management runtime.

## Platform

ANYCORE runs on Linux and Windows (x64).

- Linux: `./compile.sh` -> `build/anycore256.so`
- Windows: `./compile.sh windows` -> `build/anycore256.dll`, cross-compiled on Linux with mingw-w64
  (`x86_64-w64-mingw32-gcc`). The DLL needs only `KERNEL32.dll` and `msvcrt.dll`.

Every call into a module (`start`, `loop`, `clean`) runs on that module's own thread.

## License

GPLv2 with the ANYCORE/VANILLA linking exception (the same license for ANYCORE and every VANILLA module): engine
modules, games, applications and editor extensions that load or link this library may keep their own license and
stay closed source; changes to the library itself stay under the GPL. See `LICENSE`.
