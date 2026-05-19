#include "mainwindow.h"
#include "glwidget.h"
#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include <QFileDialog>
#include <QMessageBox>
#include <QStatusBar>
#include <QLabel>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QWidget>
#include <QGroupBox>
#include <QPushButton>
#include <QFileInfo>
#include <QDoubleSpinBox>
#include <QLabel>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(tr("G-code Viewer"));
    resize(1280, 800);

    m_glWidget = new GLWidget(this);

    QPushButton *openBtn = new QPushButton(tr("打开G-code文件"), this);
    openBtn->setMinimumHeight(35);
    connect(openBtn, &QPushButton::clicked, this, &MainWindow::openFile);

    QPushButton *openFixtureBtn = new QPushButton(tr("加载夹具STL"), this);
    openFixtureBtn->setMinimumHeight(35);
    connect(openFixtureBtn, &QPushButton::clicked, this, &MainWindow::openFixture);

    QPushButton *resetBtn = new QPushButton(tr("重置视图"), this);
    resetBtn->setMinimumHeight(35);
    connect(resetBtn, &QPushButton::clicked, this, &MainWindow::resetView);

    QLabel *thresholdLabel = new QLabel(tr("安全距离 (mm):"), this);
    m_thresholdSpin = new QDoubleSpinBox(this);
    m_thresholdSpin->setRange(0.1, 50.0);
    m_thresholdSpin->setSingleStep(0.5);
    m_thresholdSpin->setValue(5.0);
    m_thresholdSpin->setDecimals(1);
    connect(m_thresholdSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, &MainWindow::onThresholdChanged);

    QVBoxLayout *controlLayout = new QVBoxLayout();
    controlLayout->addWidget(openBtn);
    controlLayout->addWidget(openFixtureBtn);
    controlLayout->addWidget(resetBtn);
    controlLayout->addSpacing(10);
    controlLayout->addWidget(thresholdLabel);
    controlLayout->addWidget(m_thresholdSpin);
    controlLayout->addStretch();

    QGroupBox *controlGroup = new QGroupBox(tr("控制"), this);
    controlGroup->setLayout(controlLayout);

    m_fileInfoLabel = new QLabel(tr("G-code: 未加载"), this);
    m_segmentCountLabel = new QLabel(tr("路径段: 0"), this);
    m_boundsLabel = new QLabel(tr("范围: -"), this);
    m_fixtureInfoLabel = new QLabel(tr("夹具: 未加载"), this);
    m_collisionInfoLabel = new QLabel(tr("碰撞: 无"), this);
    m_collisionInfoLabel->setStyleSheet("color: #00cc00; font-weight: bold;");

    QVBoxLayout *infoLayout = new QVBoxLayout();
    infoLayout->addWidget(m_fileInfoLabel);
    infoLayout->addWidget(m_segmentCountLabel);
    infoLayout->addWidget(m_boundsLabel);
    infoLayout->addSpacing(10);
    infoLayout->addWidget(m_fixtureInfoLabel);
    infoLayout->addWidget(m_collisionInfoLabel);

    QGroupBox *infoGroup = new QGroupBox(tr("信息"), this);
    infoGroup->setLayout(infoLayout);

    QVBoxLayout *rightLayout = new QVBoxLayout();
    rightLayout->addWidget(controlGroup);
    rightLayout->addWidget(infoGroup);
    rightLayout->addStretch();

    QWidget *rightPanel = new QWidget(this);
    rightPanel->setLayout(rightLayout);
    rightPanel->setFixedWidth(240);

    QHBoxLayout *mainLayout = new QHBoxLayout();
    mainLayout->addWidget(m_glWidget, 1);
    mainLayout->addWidget(rightPanel);

    QWidget *centralWidget = new QWidget(this);
    centralWidget->setLayout(mainLayout);
    setCentralWidget(centralWidget);

    createActions();
    createMenus();

    statusBar()->showMessage(tr("就绪 - 请打开G-code文件"));
}

MainWindow::~MainWindow()
{
}

void MainWindow::createActions()
{
}

void MainWindow::createMenus()
{
    QMenu *fileMenu = menuBar()->addMenu(tr("文件(&F)"));

    QAction *openAct = new QAction(tr("打开G-code(&O)..."), this);
    openAct->setShortcut(QKeySequence::Open);
    connect(openAct, &QAction::triggered, this, &MainWindow::openFile);
    fileMenu->addAction(openAct);

    QAction *openFixtureAct = new QAction(tr("加载夹具STL(&L)..."), this);
    openFixtureAct->setShortcut(QKeySequence("Ctrl+L"));
    connect(openFixtureAct, &QAction::triggered, this, &MainWindow::openFixture);
    fileMenu->addAction(openFixtureAct);

    fileMenu->addSeparator();

    QAction *exitAct = new QAction(tr("退出(&X)"), this);
    exitAct->setShortcut(QKeySequence::Quit);
    connect(exitAct, &QAction::triggered, this, &QWidget::close);
    fileMenu->addAction(exitAct);

    QMenu *viewMenu = menuBar()->addMenu(tr("视图(&V)"));

    QAction *resetAct = new QAction(tr("重置视图(&R)"), this);
    connect(resetAct, &QAction::triggered, this, &MainWindow::resetView);
    viewMenu->addAction(resetAct);

    QMenu *helpMenu = menuBar()->addMenu(tr("帮助(&H)"));

    QAction *aboutAct = new QAction(tr("关于(&A)..."), this);
    connect(aboutAct, &QAction::triggered, this, &MainWindow::about);
    helpMenu->addAction(aboutAct);
}

void MainWindow::openFile()
{
    QString fileName = QFileDialog::getOpenFileName(
        this,
        tr("打开G-code文件"),
        "",
        tr("G-code Files (*.nc *.gcode *.g *.txt);;All Files (*)")
    );

    if (fileName.isEmpty()) {
        return;
    }

    if (m_parser.parseFile(fileName)) {
        m_currentFile = fileName;
        m_glWidget->setSegments(m_parser.getSegments());
        m_glWidget->setBounds(m_parser.getMinBounds(), m_parser.getMaxBounds());
        updateStatusInfo();
        updateCollisionInfo();

        QFileInfo fileInfo(fileName);
        statusBar()->showMessage(tr("已加载: %1").arg(fileInfo.fileName()));
    } else {
        QMessageBox::warning(
            this,
            tr("错误"),
            tr("无法解析文件:\n%1").arg(m_parser.getError())
        );
    }
}

void MainWindow::openFixture()
{
    QString fileName = QFileDialog::getOpenFileName(
        this,
        tr("加载夹具STL文件"),
        "",
        tr("STL Files (*.stl);;All Files (*)")
    );

    if (fileName.isEmpty()) {
        return;
    }

    if (m_fixtureLoader.loadFile(fileName)) {
        m_currentFixtureFile = fileName;
        m_glWidget->setFixtureModel(&m_fixtureLoader);
        updateCollisionInfo();

        QFileInfo fileInfo(fileName);
        int triCount = m_fixtureLoader.getTriangles().size();
        m_fixtureInfoLabel->setText(tr("夹具: %1\n三角面片: %2")
            .arg(fileInfo.fileName()).arg(triCount));

        statusBar()->showMessage(tr("夹具已加载: %1").arg(fileInfo.fileName()));
    } else {
        QMessageBox::warning(
            this,
            tr("错误"),
            tr("无法加载STL文件:\n%1").arg(m_fixtureLoader.getError())
        );
    }
}

void MainWindow::onThresholdChanged(double value)
{
    m_glWidget->setSafetyThreshold(static_cast<float>(value));
    updateCollisionInfo();
}

void MainWindow::resetView()
{
    m_glWidget->resetView();
    statusBar()->showMessage(tr("视图已重置"));
}

void MainWindow::about()
{
    QMessageBox::about(
        this,
        tr("关于G-code Viewer"),
        tr("<h3>G-code Viewer</h3>"
           "<p>基于Qt和OpenGL的G-code可视化与碰撞检测工具</p>"
           "<p>支持标准ISO 6983 G-code解析</p>"
           "<p>支持STL格式夹具模型加载与碰撞检测</p>"
           "<p><b>操作说明:</b></p>"
           "<ul>"
           "<li>鼠标滚轮: 缩放视图</li>"
           "<li>鼠标左键/中键拖拽: 平移视图</li>"
           "<li>红色路径: 存在碰撞风险</li>"
           "</ul>")
    );
}

void MainWindow::updateStatusInfo()
{
    QFileInfo fileInfo(m_currentFile);
    m_fileInfoLabel->setText(tr("G-code: %1").arg(fileInfo.fileName()));

    int lineCount = 0;
    int arcCount = 0;
    const QVector<PathSegment>& segments = m_parser.getSegments();
    for (const PathSegment& seg : segments) {
        if (seg.type == PathSegment::Line) {
            lineCount++;
        } else {
            arcCount++;
        }
    }
    m_segmentCountLabel->setText(tr("路径段: %1 (直线:%2 圆弧:%3)")
        .arg(segments.size()).arg(lineCount).arg(arcCount));

    QVector3D minB = m_parser.getMinBounds();
    QVector3D maxB = m_parser.getMaxBounds();
    m_boundsLabel->setText(tr("范围: X[%.1f, %.1f]\nY[%.1f, %.1f] Z[%.1f, %.1f]")
        .arg(minB.x()).arg(maxB.x())
        .arg(minB.y()).arg(maxB.y())
        .arg(minB.z()).arg(maxB.z()));
}

void MainWindow::updateCollisionInfo()
{
    int collisions = m_glWidget->getCollisionCount();
    int total = m_parser.getSegments().size();

    if (total == 0) {
        m_collisionInfoLabel->setText(tr("碰撞: 无数据"));
        m_collisionInfoLabel->setStyleSheet("color: #888888;");
    } else if (!m_fixtureLoader.isLoaded()) {
        m_collisionInfoLabel->setText(tr("碰撞: 未加载夹具"));
        m_collisionInfoLabel->setStyleSheet("color: #888888;");
    } else if (collisions > 0) {
        m_collisionInfoLabel->setText(tr("碰撞警告: %1 / %2 段")
            .arg(collisions).arg(total));
        m_collisionInfoLabel->setStyleSheet("color: #ff3333; font-weight: bold;");
    } else {
        m_collisionInfoLabel->setText(tr("碰撞: 安全"));
        m_collisionInfoLabel->setStyleSheet("color: #00cc00; font-weight: bold;");
    }
}
