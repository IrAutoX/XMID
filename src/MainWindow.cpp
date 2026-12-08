#include "MainWindow.h"
#include "ModelViewport.h"
#include "XmidFile.h"
#include <QAction>
#include <QFileDialog>
#include <QFileInfo>
#include <QLabel>
#include <QMenuBar>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QSplitter>
#include <QStatusBar>
#include <QTime>
#include <QToolBar>
#include <QTreeWidget>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent):QMainWindow(parent) {
    setWindowTitle("XMID Studio"); resize(1440,900); setMinimumSize(1050,680);
    auto *bar=addToolBar("Main"); bar->setMovable(false); bar->setIconSize(QSize(18,18));
    auto *import=bar->addAction("Import Model");
    auto *open=bar->addAction("Open XMID");
    auto *save=bar->addAction("Export XMID");
    bar->addSeparator();
    auto *about=bar->addAction("About");
    connect(import,&QAction::triggered,this,&MainWindow::openModel);
    connect(open,&QAction::triggered,this,&MainWindow::openXmid);
    connect(save,&QAction::triggered,this,&MainWindow::exportXmid);
    connect(about,&QAction::triggered,this,[this]{
        QMessageBox::about(this,"About XMID Studio","XMID Studio 0.1.0\nA native model conversion and inspection tool for iRx.\nBuilt with Qt 6 and Assimp.");
    });

    auto *root=new QWidget(this); auto *layout=new QVBoxLayout(root);
    layout->setContentsMargins(8,8,8,8); layout->setSpacing(8);
    auto *split=new QSplitter(Qt::Horizontal,root);
    auto *left=new QWidget(split); auto *ll=new QVBoxLayout(left); ll->setContentsMargins(0,0,0,0);
    auto *assetLabel=new QLabel("ASSET CONTENTS",left); assetLabel->setObjectName("sectionTitle");
    m_assetTree=new QTreeWidget(left); m_assetTree->setHeaderHidden(true); m_assetTree->setMinimumWidth(190);
    ll->addWidget(assetLabel); ll->addWidget(m_assetTree,1);
    m_viewport=new ModelViewport(split);
    auto *right=new QWidget(split); auto *rl=new QVBoxLayout(right); rl->setContentsMargins(0,0,0,0);
    auto *animLabel=new QLabel("ANIMATION CLIPS",right); animLabel->setObjectName("sectionTitle");
    m_animationTree=new QTreeWidget(right); m_animationTree->setHeaderLabels({"Clip","Channels"}); m_animationTree->setMinimumWidth(230);
    auto *infoLabel=new QLabel("XMID FORMAT",right); infoLabel->setObjectName("sectionTitle");
    auto *info=new QLabel("Version 1\nMeshes, vertex attributes, indices, bone hierarchy and skeletal animation key tracks.",right);
    info->setWordWrap(true); info->setObjectName("muted");
    rl->addWidget(animLabel); rl->addWidget(m_animationTree,2); rl->addWidget(infoLabel); rl->addWidget(info);
    split->addWidget(left); split->addWidget(m_viewport); split->addWidget(right);
    split->setStretchFactor(0,1); split->setStretchFactor(1,4); split->setStretchFactor(2,1);
    layout->addWidget(split,1);
    auto *logLabel=new QLabel("CONVERSION LOG",root); logLabel->setObjectName("sectionTitle");
    m_log=new QPlainTextEdit(root); m_log->setReadOnly(true); m_log->setMaximumBlockCount(500); m_log->setFixedHeight(112);
    layout->addWidget(logLabel); layout->addWidget(m_log); setCentralWidget(root);
    m_status=new QLabel("Ready",this); statusBar()->addWidget(m_status,1);
    setStyleSheet(R"(
        QMainWindow,QWidget { background:#171b22;color:#e4e9f0; }
        QToolBar { background:#202630;border:0;border-bottom:1px solid #303946;spacing:7px;padding:7px; }
        QToolButton { background:#2b3542;border:1px solid #3b4858;border-radius:5px;padding:7px 12px;color:#eaf0f7; }
        QToolButton:hover { background:#39485a; }
        QTreeWidget,QPlainTextEdit { background:#11161d;border:1px solid #303946;border-radius:5px; }
        QTreeWidget::item { padding:5px; }
        QTreeWidget::item:selected { background:#294d70; }
        QLabel#sectionTitle { color:#9eacbd;font-size:10px;font-weight:700;letter-spacing:1px;padding:5px 2px; }
        QLabel#muted { color:#8793a3; }
        QStatusBar { background:#202630;border-top:1px solid #303946;color:#9eacbd; }
        QSplitter::handle { background:#303946;width:3px; }
    )");
    appendLog("XMID Studio initialized.");
    appendLog("Import a model to inspect geometry, skeleton and animation tracks.");
}
void MainWindow::openModel() {
    const QString path=QFileDialog::getOpenFileName(this,"Import 3D Model",{},
        "3D Models (*.fbx *.gltf *.glb *.obj *.dae *.3ds *.blend *.md2 *.md3 *.smd *.x *.ply *.stl);;All Files (*)");
    if(path.isEmpty()) return;
    XmidDocument imported; QString error;
    if(!ModelImporter::importFile(path,imported,error)) {
        QMessageBox::critical(this,"Import failed",error); appendLog("Import failed: "+error); return;
    }
    m_document=std::move(imported); updateInterface();
    appendLog("Imported "+QFileInfo(path).fileName());
    appendLog(QString("%1 meshes, %2 vertices, %3 triangles, %4 bones, %5 animation clips")
        .arg(m_document.meshes.size()).arg(m_document.vertexCount()).arg(m_document.triangleCount())
        .arg(m_document.bones.size()).arg(m_document.animations.size()));
    m_status->setText(QFileInfo(path).fileName());
}
void MainWindow::openXmid() {
    const QString path=QFileDialog::getOpenFileName(this,"Open XMID Model",{},"XMID Model (*.xmid)");
    if(path.isEmpty()) return;
    XmidDocument loaded; QString error;
    if(!XmidFile::load(path,loaded,error)) {
        QMessageBox::critical(this,"XMID load failed",error); appendLog("XMID load failed: "+error); return;
    }
    m_document=std::move(loaded); updateInterface(); appendLog("Loaded "+QFileInfo(path).fileName());
    m_status->setText(QFileInfo(path).fileName());
}
void MainWindow::exportXmid() {
    if(m_document.isEmpty()) { QMessageBox::information(this,"Nothing to export","Import a model before exporting XMID."); return; }
    QString path=QFileDialog::getSaveFileName(this,"Export XMID","model.xmid","XMID Model (*.xmid)");
    if(path.isEmpty()) return;
    if(!path.endsWith(".xmid",Qt::CaseInsensitive)) path+=".xmid";
    QString error;
    if(!XmidFile::save(path,m_document,error)) {
        QMessageBox::critical(this,"Export failed",error); appendLog("Export failed: "+error); return;
    }
    appendLog("Exported "+path); statusBar()->showMessage("XMID export completed",5000);
}
void MainWindow::updateInterface() {
    m_viewport->setDocument(&m_document); m_assetTree->clear(); m_animationTree->clear();
    auto *meshes=new QTreeWidgetItem(m_assetTree,{"Meshes"});
    for(const auto &m:m_document.meshes) new QTreeWidgetItem(meshes,{m.name});
    auto *bones=new QTreeWidgetItem(m_assetTree,{"Skeleton"});
    for(const auto &b:m_document.bones) new QTreeWidgetItem(bones,{b.name});
    meshes->setExpanded(true); bones->setExpanded(true);
    for(const auto &a:m_document.animations)
        new QTreeWidgetItem(m_animationTree,{a.name,QString::number(a.channels.size())});
}
void MainWindow::appendLog(const QString &message) {
    m_log->appendPlainText("["+QTime::currentTime().toString("HH:mm:ss")+"] "+message);
}
