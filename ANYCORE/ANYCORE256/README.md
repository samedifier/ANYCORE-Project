# ANYCORE256

ANYCORE is an entity and scene management runtime.

## Platform

Linux and Windows (x64). The Windows build is cross-compiled on Linux with mingw-w64.

- Linux: `./compile.sh` -> `build/anycore256.so`
- Windows: `./compile.sh windows` -> `build/anycore256.dll`
- 2D: `ANYCORE_SPACE=2 ./compile.sh` -> `build/anycore256_2d.so`
  (with `windows`: `build/anycore256_2d.dll`)

## License

GPLv2 with the ANYCORE/VANILLA linking exception (the same license for ANYCORE and every VANILLA module): engine
modules, games, applications and editor extensions that load or link this library may keep their own license and
stay closed source; changes to the library itself stay under the GPL. See `LICENSE`.
