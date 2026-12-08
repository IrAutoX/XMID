#include "ModelDocument.h"
#include <QFileInfo>
#include <QHash>
#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>

qsizetype XmidDocument::vertexCount() const {
    qsizetype n = 0;
    for (const auto &m : meshes) n += m.vertices.size();
    return n;
}
qsizetype XmidDocument::triangleCount() const {
    qsizetype n = 0;
    for (const auto &m : meshes) n += m.indices.size() / 3;
    return n;
}
bool XmidDocument::isEmpty() const { return meshes.isEmpty(); }

static QMatrix4x4 matrixFromAssimp(const aiMatrix4x4 &m) {
    QMatrix4x4 r;
    r(0,0)=m.a1; r(0,1)=m.a2; r(0,2)=m.a3; r(0,3)=m.a4;
    r(1,0)=m.b1; r(1,1)=m.b2; r(1,2)=m.b3; r(1,3)=m.b4;
    r(2,0)=m.c1; r(2,1)=m.c2; r(2,2)=m.c3; r(2,3)=m.c4;
    r(3,0)=m.d1; r(3,1)=m.d2; r(3,2)=m.d3; r(3,3)=m.d4;
    return r;
}
static void readNodes(const aiNode *node, qint32 parent, QHash<QString,qint32> &map, QVector<XmidBone> &bones) {
    const qint32 id = bones.size();
    XmidBone b;
    b.name = QString::fromUtf8(node->mName.C_Str());
    b.parent = parent;
    b.inverseBind = matrixFromAssimp(node->mTransformation).inverted();
    bones.push_back(b);
    map.insert(b.name, id);
    for (unsigned int i=0; i<node->mNumChildren; ++i) readNodes(node->mChildren[i], id, map, bones);
}
bool ModelImporter::importFile(const QString &path, XmidDocument &document, QString &error) {
    Assimp::Importer importer;
    const aiScene *scene = importer.ReadFile(path.toStdString(),
        aiProcess_Triangulate | aiProcess_JoinIdenticalVertices | aiProcess_GenSmoothNormals |
        aiProcess_LimitBoneWeights | aiProcess_ImproveCacheLocality | aiProcess_SortByPType);
    if (!scene || !scene->mRootNode) {
        error = QString::fromUtf8(importer.GetErrorString());
        if (error.isEmpty()) error = "The selected file could not be imported.";
        return false;
    }
    XmidDocument result;
    result.sourcePath = QFileInfo(path).absoluteFilePath();
    QHash<QString,qint32> boneMap;
    readNodes(scene->mRootNode, -1, boneMap, result.bones);

    for (unsigned int mi=0; mi<scene->mNumMeshes; ++mi) {
        const aiMesh *src = scene->mMeshes[mi];
        if (!src || !src->HasPositions()) continue;
        XmidMesh mesh;
        mesh.name = QString::fromUtf8(src->mName.C_Str());
        if (mesh.name.isEmpty()) mesh.name = QString("Mesh %1").arg(mi+1);
        if (src->mMaterialIndex < scene->mNumMaterials) {
            aiString name;
            scene->mMaterials[src->mMaterialIndex]->Get(AI_MATKEY_NAME, name);
            mesh.material = QString::fromUtf8(name.C_Str());
        }
        mesh.vertices.resize(src->mNumVertices);
        for (unsigned int vi=0; vi<src->mNumVertices; ++vi) {
            auto &v = mesh.vertices[static_cast<qsizetype>(vi)];
            const auto &p = src->mVertices[vi];
            v.position = QVector3D(p.x,p.y,p.z);
            if (src->HasNormals()) {
                const auto &n = src->mNormals[vi];
                v.normal = QVector3D(n.x,n.y,n.z).normalized();
            }
            if (src->HasTextureCoords(0)) {
                const auto &uv = src->mTextureCoords[0][vi];
                v.uv = QVector2D(uv.x,uv.y);
            }
        }
        for (unsigned int fi=0; fi<src->mNumFaces; ++fi) {
            const aiFace &face = src->mFaces[fi];
            if (face.mNumIndices == 3)
                for (unsigned int k=0; k<3; ++k) mesh.indices.push_back(face.mIndices[k]);
        }
        for (unsigned int bi=0; bi<src->mNumBones; ++bi) {
            const aiBone *sb = src->mBones[bi];
            const QString name = QString::fromUtf8(sb->mName.C_Str());
            qint32 boneId = boneMap.value(name,-1);
            if (boneId < 0) {
                XmidBone b;
                b.name = name;
                b.inverseBind = matrixFromAssimp(sb->mOffsetMatrix);
                boneId = result.bones.size();
                result.bones.push_back(b);
                boneMap.insert(name,boneId);
            }
            for (unsigned int wi=0; wi<sb->mNumWeights; ++wi) {
                const auto &weight = sb->mWeights[wi];
                if (weight.mVertexId >= static_cast<unsigned int>(mesh.vertices.size())) continue;
                auto &v = mesh.vertices[static_cast<qsizetype>(weight.mVertexId)];
                for (int slot=0; slot<4; ++slot) {
                    if (v.weights[slot] == 0.0f) {
                        v.boneIds[slot] = static_cast<float>(boneId);
                        v.weights[slot] = weight.mWeight;
                        break;
                    }
                }
            }
        }
        for (auto &v : mesh.vertices) {
            const float total = v.weights.x()+v.weights.y()+v.weights.z()+v.weights.w();
            if (total > 0.0f) v.weights /= total;
        }
        if (!mesh.vertices.isEmpty() && !mesh.indices.isEmpty()) result.meshes.push_back(std::move(mesh));
    }

    for (unsigned int ai=0; ai<scene->mNumAnimations; ++ai) {
        const aiAnimation *src = scene->mAnimations[ai];
        XmidAnimation animation;
        animation.name = QString::fromUtf8(src->mName.C_Str());
        if (animation.name.isEmpty()) animation.name = QString("Animation %1").arg(ai+1);
        animation.duration = src->mDuration;
        animation.ticksPerSecond = src->mTicksPerSecond;
        for (unsigned int ci=0; ci<src->mNumChannels; ++ci) {
            const aiNodeAnim *sc = src->mChannels[ci];
            XmidAnimationChannel channel;
            channel.nodeName = QString::fromUtf8(sc->mNodeName.C_Str());
            for (unsigned int i=0; i<sc->mNumPositionKeys; ++i) {
                const auto &k=sc->mPositionKeys[i];
                channel.positions.push_back({k.mTime,QVector3D(k.mValue.x,k.mValue.y,k.mValue.z)});
            }
            for (unsigned int i=0; i<sc->mNumRotationKeys; ++i) {
                const auto &k=sc->mRotationKeys[i];
                channel.rotations.push_back({k.mTime,QQuaternion(k.mValue.w,k.mValue.x,k.mValue.y,k.mValue.z)});
            }
            for (unsigned int i=0; i<sc->mNumScalingKeys; ++i) {
                const auto &k=sc->mScalingKeys[i];
                channel.scales.push_back({k.mTime,QVector3D(k.mValue.x,k.mValue.y,k.mValue.z)});
            }
            animation.channels.push_back(std::move(channel));
        }
        result.animations.push_back(std::move(animation));
    }
    if (result.meshes.isEmpty()) {
        error = "The imported scene contains no triangle meshes.";
        return false;
    }
    document = std::move(result);
    return true;
}
