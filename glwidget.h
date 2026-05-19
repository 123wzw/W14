#ifndef GLWIDGET_H
#define GLWIDGET_H

#include <QOpenGLWidget>
#include <QOpenGLFunctions>
#include <QVector3D>
#include <QVector2D>
#include <QPoint>
#include <QMatrix4x4>
#include "gcodeparser.h"
#include "stlloader.h"

class GLWidget : public QOpenGLWidget, protected QOpenGLFunctions
{
    Q_OBJECT

public:
    explicit GLWidget(QWidget *parent = nullptr);
    ~GLWidget();

    void setSegments(const QVector<PathSegment>& segments);
    void setBounds(const QVector3D& minBounds, const QVector3D& maxBounds);
    void resetView();

    void setFixtureModel(const StlLoader* fixture);
    void setSafetyThreshold(float threshold);
    float getSafetyThreshold() const;
    int getCollisionCount() const;

protected:
    void initializeGL() override;
    void resizeGL(int w, int h) override;
    void paintGL() override;

    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

private:
    void drawGrid();
    void drawAxes();
    void drawPath();
    void drawFixture();
    void drawArc(const QVector3D& start, const QVector3D& end, const QVector3D& center, bool clockwise, bool collision);
    bool checkSegmentCollision(const QVector3D& start, const QVector3D& end);

    QVector<PathSegment> m_segments;
    QVector3D m_minBounds;
    QVector3D m_maxBounds;

    float m_scale;
    QVector2D m_offset;
    QPoint m_lastMousePos;
    bool m_panning;

    const StlLoader* m_fixture;
    float m_safetyThreshold;
    int m_collisionCount;
};

#endif
