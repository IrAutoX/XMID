#pragma once
#include "ModelDocument.h"
#include <QMainWindow>
class ModelViewport;
class QTreeWidget;
class QLabel;
class QPlainTextEdit;
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent=nullptr);
private:
    void openModel();
    void openXmid();
    void exportXmid();
    void updateInterface();
    void appendLog(const QString &message);
    XmidDocument m_document;
    ModelViewport *m_viewport=nullptr;
    QTreeWidget *m_assetTree=nullptr;
    QTreeWidget *m_animationTree=nullptr;
    QPlainTextEdit *m_log=nullptr;
    QLabel *m_status=nullptr;
};
