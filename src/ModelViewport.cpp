#include "ModelViewport.h"
#include <QMouseEvent>
#include <QPainter>
#include <QWheelEvent>
#include <algorithm>
#include <cmath>
ModelViewport::ModelViewport(QWidget *p):QWidget(p) {
    setMinimumSize(420,320); setMouseTracking(true); setFocusPolicy(Qt::StrongFocus);
}
void ModelViewport::setDocument(const XmidDocument *d) { m_document=d; update(); }
void ModelViewport::paintEvent(QPaintEvent *) {
    QPainter p(this); p.setRenderHint(QPainter::Antialiasing); p.fillRect(rect(),QColor("#101319"));
    p.setPen(QColor("#202833"));
    for(int x=0;x<width();x+=32) p.drawLine(x,0,x,height());
    for(int y=0;y<height();y+=32) p.drawLine(0,y,width(),y);
    if(!m_document || m_document->isEmpty()) {
        p.setPen(QColor("#8994a4"));
        p.drawText(rect(),Qt::AlignCenter,"Drop a model here\n\nImport FBX, GLB, OBJ, DAE, MD2, MD3 and more");
        return;
    }
    QVector3D lo(1e9f,1e9f,1e9f),hi(-1e9f,-1e9f,-1e9f);
    for(const auto &m:m_document->meshes) for(const auto &v:m.vertices) {
        lo.setX(std::min(lo.x(),v.position.x())); lo.setY(std::min(lo.y(),v.position.y())); lo.setZ(std::min(lo.z(),v.position.z()));
        hi.setX(std::max(hi.x(),v.position.x())); hi.setY(std::max(hi.y(),v.position.y())); hi.setZ(std::max(hi.z(),v.position.z()));
    }
    const QVector3D center=(lo+hi)*0.5f;
    const float extent=std::max({hi.x()-lo.x(),hi.y()-lo.y(),hi.z()-lo.z(),0.001f});
    const float scale=std::min(width(),height())*0.68f/extent*m_zoom;
    const float yaw=qDegreesToRadians(m_yaw),pitch=qDegreesToRadians(m_pitch);
    const float cy=std::cos(yaw),sy=std::sin(yaw),cp=std::cos(pitch),sp=std::sin(pitch);
    struct Face { QPolygonF polygon; float depth; QColor color; };
    QVector<Face> faces;
    for(const auto &m:m_document->meshes) for(qsizetype i=0;i+2<m.indices.size();i+=3) {
        QPolygonF poly; float depth=0; QVector3D normal;
        for(int k=0;k<3;++k) {
            const quint32 index=m.indices[i+k];
            if(index>=static_cast<quint32>(m.vertices.size())) continue;
            const auto &vertex=m.vertices[static_cast<qsizetype>(index)];
            const QVector3D v=vertex.position-center;
            const float x=v.x()*cy-v.z()*sy,z=v.x()*sy+v.z()*cy;
            const float y=v.y()*cp-z*sp,zz=v.y()*sp+z*cp;
            poly<<QPointF(width()*0.5+x*scale,height()*0.5-y*scale);
            depth+=zz; normal+=vertex.normal;
        }
        if(poly.size()!=3) continue;
        const float light=std::clamp(0.42f+std::abs(normal.normalized().y())*0.45f,0.3f,0.9f);
        faces.push_back({poly,depth/3,QColor::fromRgbF(0.24f*light,0.48f*light,0.72f*light)});
    }
    std::sort(faces.begin(),faces.end(),[](const Face &a,const Face &b){return a.depth<b.depth;});
    p.setPen(QPen(QColor("#9ab6d3"),0.65));
    for(const auto &face:faces) { p.setBrush(face.color); p.drawPolygon(face.polygon); }
    p.setPen(QColor("#aab5c4"));
    p.drawText(QRect(18,12,width()-36,24),Qt::AlignLeft,
        QString("%1 meshes  •  %2 triangles  •  %3 bones").arg(m_document->meshes.size()).arg(m_document->triangleCount()).arg(m_document->bones.size()));
    p.setPen(QColor("#6f7d8f"));
    p.drawText(QRect(18,height()-28,width()-36,20),Qt::AlignLeft,"Drag to orbit  •  Scroll to zoom");
}
void ModelViewport::mousePressEvent(QMouseEvent *e) { m_lastMouse=e->pos(); }
void ModelViewport::mouseMoveEvent(QMouseEvent *e) {
    if(e->buttons()&Qt::LeftButton) {
        const QPoint d=e->pos()-m_lastMouse; m_yaw+=d.x()*0.6f;
        m_pitch=std::clamp(m_pitch+d.y()*0.5f,-89.0f,89.0f); update();
    }
    m_lastMouse=e->pos();
}
void ModelViewport::wheelEvent(QWheelEvent *e) {
    m_zoom=std::clamp(m_zoom*(e->angleDelta().y()>0?1.12f:0.89f),0.1f,8.0f); update();
}
