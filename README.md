# XMID

XMID is the custom model format and asset pipeline for the iRx engine.

## XMID Studio

XMID Studio is a native Windows desktop application built with C++17, Qt 6 Widgets and Assimp.

### Implemented foundation

- Import common 3D formats through Assimp.
- Read mesh positions, normals, UVs, triangle indices and up to four bone influences per vertex.
- Preserve node hierarchy, inverse bind matrices and skeletal animation position, rotation and scale tracks.
- Inspect mesh, skeleton and animation metadata.
- Orbit and zoom a mesh preview.
- Write and read versioned little-endian XMID files.
- Validate file versions, element limits and mesh indices.
- Build on Windows with GitHub Actions.

### Build

Install Qt 6.8 or newer and vcpkg, then install dependencies from vcpkg.json.

PowerShell:
    cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake" -DCMAKE_PREFIX_PATH="$env:QT_ROOT_DIR"
    cmake --build build --config Release

### XMID v1

The file begins with the XMID signature and a version field. Version 1 stores meshes, vertex attributes, indices, bone hierarchy, inverse bind matrices, animation clips and position/rotation/scale key tracks.

### Current limitations

- The viewport currently displays bind-pose geometry. Skeletal animation evaluation and skinning preview are the next milestone.
- Texture extraction and material conversion are not yet implemented.
- Valve Source MDL packages require a dedicated importer. Assimp support for general formats does not imply full Source package support; MDL, VVD, VTX, VTF and VMT compatibility must be implemented and tested explicitly.
- The current preview is a mesh inspection view, not the final iRx renderer.

## Roadmap

1. Stabilize the XMID v1 binary specification and add round-trip tests.
2. Add animation evaluation and skinning in the Studio preview.
3. Add material and texture conversion.
4. Implement a dedicated Valve Source importer.
5. Publish the standalone XMID SDK and integrate the runtime loader into iRx.
