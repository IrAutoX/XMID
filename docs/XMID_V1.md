# XMID Binary Format v1

Status: implementation draft. Do not treat v1 as frozen until the SDK round-trip tests and iRx runtime loader are in place.

## File header

All integer and floating-point fields are little-endian. Strings use the QDataStream Qt 6.5 QString representation in this initial implementation.

| Field | Type | Meaning |
|---|---:|---|
| Signature | 4 bytes | ASCII XMID |
| Version | uint32 | 1 |
| Mesh count | uint32 | Number of mesh records |
| Bone count | uint32 | Number of node/bone records |
| Animation count | uint32 | Number of animation clips |

## Mesh record

Each mesh stores a QString name, QString material identifier, uint32 vertex count and uint32 index count.

Each vertex stores position (3 float32), normal (3 float32), UV (2 float32), four bone indices (4 float32) and four normalized bone weights (4 float32). Indices are uint32 triangle-list indices relative to the mesh vertex array.

## Node and bone record

Each record stores a QString node name, int32 parent index, 4x4 local bind transform and 4x4 inverse bind matrix. Parent -1 denotes a root node. Nodes are stored parent-first.

## Animation record

Each clip stores its QString name, float64 duration in source ticks, float64 ticks-per-second and uint32 channel count.

Each channel stores a node name followed by position, rotation and scale key arrays. Vector keys store float64 time plus three float32 values. Rotation keys store float64 time plus quaternion components in scalar, x, y, z order.

## Current limitations

- Version 1 is a sequential stream, not yet a chunked container. Future versions should add chunk tables, offsets, compression and optional checksums.
- QString encoding currently follows Qt's QDataStream representation. The standalone runtime SDK must implement that representation or v2 should move to a fixed UTF-8 string encoding.
- Vertex influences are limited to four and are normalized during import.
- Material names are metadata only; texture payloads and shader parameters are not yet stored.
- The Studio importer and preview are an early foundation. The iRx runtime reader is not implemented yet.
