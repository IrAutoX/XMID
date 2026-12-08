#pragma once
#include <QMatrix4x4>
#include <QQuaternion>
#include <QString>
#include <QVector>
#include <QVector2D>
#include <QVector3D>
#include <QVector4D>
struct XmidVertex {
    QVector3D position;
    QVector3D normal;
    QVector2D uv;
    QVector4D boneIds;
    QVector4D weights;
};
struct XmidMesh {
    QString name;
    QString material;
    QVector<XmidVertex> vertices;
    QVector<quint32> indices;
};
struct XmidBone {
    QString name;
    qint32 parent = -1;
    QMatrix4x4 localTransform;
    QMatrix4x4 inverseBind;
};
struct XmidVectorKey { double time = 0.0; QVector3D value; };
struct XmidRotationKey { double time = 0.0; QQuaternion value; };
struct XmidAnimationChannel {
    QString nodeName;
    QVector<XmidVectorKey> positions;
    QVector<XmidRotationKey> rotations;
    QVector<XmidVectorKey> scales;
};
struct XmidAnimation {
    QString name;
    double duration = 0.0;
    double ticksPerSecond = 0.0;
    QVector<XmidAnimationChannel> channels;
};
struct XmidDocument {
    QString sourcePath;
    QVector<XmidMesh> meshes;
    QVector<XmidBone> bones;
    QVector<XmidAnimation> animations;
    qsizetype vertexCount() const;
    qsizetype triangleCount() const;
    bool isEmpty() const;
};
class ModelImporter {
public:
    static bool importFile(const QString &path, XmidDocument &document, QString &error);
};
