#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QString>
#include "gcodeparser.h"
#include "stlloader.h"

class GLWidget;
class QLabel;
class QDoubleSpinBox;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void openFile();
    void openFixture();
    void resetView();
    void about();
    void onThresholdChanged(double value);

private:
    void createActions();
    void createMenus();
    void updateStatusInfo();
    void updateCollisionInfo();

    GLWidget *m_glWidget;
    GCodeParser m_parser;
    StlLoader m_fixtureLoader;
    QString m_currentFile;
    QString m_currentFixtureFile;

    QLabel *m_fileInfoLabel;
    QLabel *m_segmentCountLabel;
    QLabel *m_boundsLabel;
    QLabel *m_fixtureInfoLabel;
    QLabel *m_collisionInfoLabel;
    QDoubleSpinBox *m_thresholdSpin;
};

#endif
