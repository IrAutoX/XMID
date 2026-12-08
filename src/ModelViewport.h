#pragma once
#include "ModelDocument.h"
#include <QWidget>
class ModelViewport : public QWidget {
    Q_OBJECT
public:
    explicit ModelViewport(QWidget *parent=nullptr);
    void setDocument(const XmidDocument *document);
protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
private:
    const XmidDocument *m_document=nullptr;
    QPoint m_lastMouse;
    float m_yaw=-25.0f;
    float m_pitch=18.0f;
    float m_zoom=1.0f;
};
