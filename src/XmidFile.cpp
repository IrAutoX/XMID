#include "XmidFile.h"
#include <QDataStream>
#include <QFile>
#include <QFileInfo>

static void writeV3(QDataStream &s,const QVector3D &v) { s<<v.x()<<v.y()<<v.z(); }
static void readV3(QDataStream &s,QVector3D &v) { float x,y,z; s>>x>>y>>z; v={x,y,z}; }
static void writeM4(QDataStream &s,const QMatrix4x4 &m) {
    for(int r=0;r<4;++r) for(int c=0;c<4;++c) s<<m(r,c);
}
static void readM4(QDataStream &s,QMatrix4x4 &m) {
    for(int r=0;r<4;++r) for(int c=0;c<4;++c) { float v; s>>v; m(r,c)=v; }
}
bool XmidFile::save(const QString &path,const XmidDocument &d,QString &error) {
    QFile f(path);
    if(!f.open(QIODevice::WriteOnly)) { error=f.errorString(); return false; }
    QDataStream s(&f);
    s.setByteOrder(QDataStream::LittleEndian);
    s.setVersion(QDataStream::Qt_6_5);
    s.writeRawData("XMID",4);
    s<<CurrentVersion<<quint32(d.meshes.size())<<quint32(d.bones.size())<<quint32(d.animations.size());
    for(const auto &m:d.meshes) {
        s<<m.name<<m.material<<quint32(m.vertices.size())<<quint32(m.indices.size());
        for(const auto &v:m.vertices) {
            writeV3(s,v.position); writeV3(s,v.normal);
            s<<v.uv.x()<<v.uv.y();
            s<<v.boneIds.x()<<v.boneIds.y()<<v.boneIds.z()<<v.boneIds.w();
            s<<v.weights.x()<<v.weights.y()<<v.weights.z()<<v.weights.w();
        }
        for(quint32 i:m.indices) s<<i;
    }
    for(const auto &b:d.bones) { s<<b.name<<b.parent; writeM4(s,b.inverseBind); }
    for(const auto &a:d.animations) {
        s<<a.name<<a.duration<<a.ticksPerSecond<<quint32(a.channels.size());
        for(const auto &c:a.channels) {
            s<<c.nodeName<<quint32(c.positions.size());
            for(const auto &k:c.positions) { s<<k.time; writeV3(s,k.value); }
            s<<quint32(c.rotations.size());
            for(const auto &k:c.rotations) s<<k.time<<k.value.scalar()<<k.value.x()<<k.value.y()<<k.value.z();
            s<<quint32(c.scales.size());
            for(const auto &k:c.scales) { s<<k.time; writeV3(s,k.value); }
        }
    }
    if(s.status()!=QDataStream::Ok) { error="Failed while writing XMID data."; return false; }
    return f.flush();
}
bool XmidFile::load(const QString &path,XmidDocument &document,QString &error) {
    QFile f(path);
    if(!f.open(QIODevice::ReadOnly)) { error=f.errorString(); return false; }
    QDataStream s(&f);
    s.setByteOrder(QDataStream::LittleEndian);
    s.setVersion(QDataStream::Qt_6_5);
    char magic[4];
    if(s.readRawData(magic,4)!=4 || QByteArray(magic,4)!="XMID") { error="Invalid XMID signature."; return false; }
    quint32 version,mc,bc,ac;
    s>>version>>mc>>bc>>ac;
    if(version!=CurrentVersion) { error=QString("Unsupported XMID version: %1").arg(version); return false; }
    if(mc>10000 || bc>100000 || ac>10000) { error="XMID header exceeds safety limits."; return false; }
    XmidDocument d;
    for(quint32 mi=0;mi<mc;++mi) {
        XmidMesh m; quint32 vc,ic;
        s>>m.name>>m.material>>vc>>ic;
        if(vc>5000000 || ic>30000000) { error="XMID mesh exceeds safety limits."; return false; }
        m.vertices.resize(vc);
        for(auto &v:m.vertices) {
            readV3(s,v.position); readV3(s,v.normal);
            float u,w; s>>u>>w; v.uv={u,w};
            s>>v.boneIds[0]>>v.boneIds[1]>>v.boneIds[2]>>v.boneIds[3];
            s>>v.weights[0]>>v.weights[1]>>v.weights[2]>>v.weights[3];
        }
        m.indices.resize(ic);
        for(auto &index:m.indices) s>>index;
        for(quint32 index:m.indices) if(index>=vc) { error="XMID contains an invalid mesh index."; return false; }
        d.meshes.push_back(std::move(m));
    }
    for(quint32 bi=0;bi<bc;++bi) {
        XmidBone b; s>>b.name>>b.parent; readM4(s,b.inverseBind); d.bones.push_back(std::move(b));
    }
    for(quint32 ai=0;ai<ac;++ai) {
        XmidAnimation a; quint32 cc;
        s>>a.name>>a.duration>>a.ticksPerSecond>>cc;
        if(cc>100000) { error="XMID animation exceeds safety limits."; return false; }
        for(quint32 ci=0;ci<cc;++ci) {
            XmidAnimationChannel c; quint32 pc,rc,sc;
            s>>c.nodeName>>pc;
            if(pc>10000000) { error="XMID position track exceeds safety limits."; return false; }
            for(quint32 i=0;i<pc;++i) { XmidVectorKey k; s>>k.time; readV3(s,k.value); c.positions.push_back(k); }
            s>>rc;
            if(rc>10000000) { error="XMID rotation track exceeds safety limits."; return false; }
            for(quint32 i=0;i<rc;++i) {
                XmidRotationKey k; float q,x,y,z; s>>k.time>>q>>x>>y>>z;
                k.value=QQuaternion(q,x,y,z); c.rotations.push_back(k);
            }
            s>>sc;
            if(sc>10000000) { error="XMID scale track exceeds safety limits."; return false; }
            for(quint32 i=0;i<sc;++i) { XmidVectorKey k; s>>k.time; readV3(s,k.value); c.scales.push_back(k); }
            a.channels.push_back(std::move(c));
        }
        d.animations.push_back(std::move(a));
    }
    if(s.status()!=QDataStream::Ok || !f.atEnd()) { error="XMID is truncated or contains invalid trailing data."; return false; }
    d.sourcePath=QFileInfo(path).absoluteFilePath();
    document=std::move(d);
    return true;
}
