#include "glwidget.h"
#include <QMouseEvent>
#include <QWheelEvent>
#include <cmath>
#include <QDebug>

GLWidget::GLWidget(QWidget *parent)
    : QOpenGLWidget(parent)
    , m_minBounds(-100, -100, -100)
    , m_maxBounds(100, 100, 100)
    , m_scale(1.0f)
    , m_offset(0, 0)
    , m_panning(false)
    , m_fixture(nullptr)
    , m_safetyThreshold(5.0f)
    , m_collisionCount(0)
{
    setFocusPolicy(Qt::StrongFocus);
}

GLWidget::~GLWidget()
{
}

void GLWidget::setSegments(const QVector<PathSegment>& segments)
{
    m_segments = segments;
    update();
}

void GLWidget::setBounds(const QVector3D& minBounds, const QVector3D& maxBounds)
{
    m_minBounds = minBounds;
    m_maxBounds = maxBounds;
    resetView();
}

void GLWidget::setFixtureModel(const StlLoader* fixture)
{
    m_fixture = fixture;
    update();
}

void GLWidget::setSafetyThreshold(float threshold)
{
    if (threshold > 0.0f) {
        m_safetyThreshold = threshold;
        update();
    }
}

float GLWidget::getSafetyThreshold() const
{
    return m_safetyThreshold;
}

int GLWidget::getCollisionCount() const
{
    return m_collisionCount;
}

void GLWidget::resetView()
{
    float width = m_maxBounds.x() - m_minBounds.x();
    float height = m_maxBounds.y() - m_minBounds.y();
    float maxDim = qMax(width, height);

    if (maxDim > 0) {
        m_scale = 1.8f / maxDim;
    } else {
        m_scale = 1.0f;
    }

    float centerX = (m_minBounds.x() + m_maxBounds.x()) / 2.0f;
    float centerY = (m_minBounds.y() + m_maxBounds.y()) / 2.0f;
    m_offset = QVector2D(-centerX * m_scale, -centerY * m_scale);

    update();
}

void GLWidget::initializeGL()
{
    initializeOpenGLFunctions();
    glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
    glEnable(GL_LINE_SMOOTH);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

void GLWidget::resizeGL(int w, int h)
{
    glViewport(0, 0, w, h);
}

void GLWidget::paintGL()
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();

    int w = width();
    int h = height();
    float aspect = (h > 0) ? (float)w / (float)h : 1.0f;

    if (w >= h) {
        glOrtho(-aspect, aspect, -1.0, 1.0, -100.0, 100.0);
    } else {
        glOrtho(-1.0, 1.0, -1.0 / aspect, 1.0 / aspect, -100.0, 100.0);
    }

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    glTranslatef(m_offset.x(), m_offset.y(), 0.0f);
    glScalef(m_scale, m_scale, m_scale);

    drawGrid();
    drawAxes();
    drawFixture();
    drawPath();
}

void GLWidget::drawGrid()
{
    glColor4f(0.3f, 0.3f, 0.35f, 0.5f);
    glLineWidth(1.0f);

    float gridSize = 10.0f;
    float range = 500.0f;

    glBegin(GL_LINES);

    for (float x = -range; x <= range; x += gridSize) {
        glVertex3f(x, -range, 0.0f);
        glVertex3f(x, range, 0.0f);
    }

    for (float y = -range; y <= range; y += gridSize) {
        glVertex3f(-range, y, 0.0f);
        glVertex3f(range, y, 0.0f);
    }

    glEnd();
}

void GLWidget::drawAxes()
{
    glLineWidth(2.0f);

    glBegin(GL_LINES);

    glColor3f(1.0f, 0.3f, 0.3f);
    glVertex3f(0.0f, 0.0f, 0.0f);
    glVertex3f(50.0f, 0.0f, 0.0f);

    glColor3f(0.3f, 1.0f, 0.3f);
    glVertex3f(0.0f, 0.0f, 0.0f);
    glVertex3f(0.0f, 50.0f, 0.0f);

    glColor3f(0.3f, 0.5f, 1.0f);
    glVertex3f(0.0f, 0.0f, 0.0f);
    glVertex3f(0.0f, 0.0f, 50.0f);

    glEnd();
}

void GLWidget::drawFixture()
{
    if (!m_fixture || !m_fixture->isLoaded()) {
        return;
    }

    const QVector<Triangle>& triangles = m_fixture->getTriangles();
    if (triangles.isEmpty()) {
        return;
    }

    glEnable(GL_DEPTH_TEST);
    glColor4f(0.7f, 0.4f, 0.2f, 0.6f);

    glBegin(GL_TRIANGLES);
    for (const Triangle& tri : triangles) {
        glNormal3f(tri.normal.x(), tri.normal.y(), tri.normal.z());
        for (int i = 0; i < 3; ++i) {
            glVertex3f(tri.vertices[i].x(), tri.vertices[i].y(), tri.vertices[i].z());
        }
    }
    glEnd();

    glDisable(GL_DEPTH_TEST);
}

void GLWidget::drawPath()
{
    if (m_segments.isEmpty()) {
        return;
    }

    glLineWidth(2.0f);
    m_collisionCount = 0;

    for (const PathSegment& segment : m_segments) {
        bool collision = false;

        if (m_fixture && m_fixture->isLoaded()) {
            collision = checkSegmentCollision(segment.start, segment.end);
            if (collision) {
                m_collisionCount++;
            }
        }

        if (segment.type == PathSegment::Line) {
            if (collision) {
                glColor3f(1.0f, 0.2f, 0.2f);
            } else {
                glColor3f(0.0f, 0.8f, 1.0f);
            }
            glBegin(GL_LINES);
            glVertex3f(segment.start.x(), segment.start.y(), segment.start.z());
            glVertex3f(segment.end.x(), segment.end.y(), segment.end.z());
            glEnd();
        } else if (segment.type == PathSegment::Arc) {
            if (collision) {
                glColor3f(1.0f, 0.2f, 0.2f);
            } else {
                glColor3f(1.0f, 0.6f, 0.2f);
            }
            drawArc(segment.start, segment.end, segment.center, segment.clockwise, collision);
        }
    }

    if (!m_segments.isEmpty()) {
        const PathSegment& last = m_segments.last();
        glPointSize(8.0f);
        glColor3f(1.0f, 1.0f, 0.0f);
        glBegin(GL_POINTS);
        glVertex3f(last.end.x(), last.end.y(), last.end.z());
        glEnd();
    }
}

void GLWidget::drawArc(const QVector3D& start, const QVector3D& end, const QVector3D& center, bool clockwise, bool collision)
{
    Q_UNUSED(collision);

    QVector3D startVec = start - center;
    QVector3D endVec = end - center;

    float radius = startVec.length();
    if (radius < 0.001f) {
        glBegin(GL_LINES);
        glVertex3f(start.x(), start.y(), start.z());
        glVertex3f(end.x(), end.y(), end.z());
        glEnd();
        return;
    }

    float startAngle = atan2(startVec.y(), startVec.x());
    float endAngle = atan2(endVec.y(), endVec.x());

    int segments = 64;
    float totalAngle = endAngle - startAngle;

    if (clockwise) {
        while (totalAngle > 0) totalAngle -= 2.0f * M_PI;
        while (totalAngle <= -2.0f * M_PI) totalAngle += 2.0f * M_PI;
    } else {
        while (totalAngle < 0) totalAngle += 2.0f * M_PI;
        while (totalAngle >= 2.0f * M_PI) totalAngle -= 2.0f * M_PI;
    }

    float angleStep = totalAngle / segments;

    glBegin(GL_LINE_STRIP);
    for (int i = 0; i <= segments; ++i) {
        float angle = startAngle + angleStep * i;
        float x = center.x() + radius * cos(angle);
        float y = center.y() + radius * sin(angle);
        float z = start.z() + (end.z() - start.z()) * i / segments;
        glVertex3f(x, y, z);
    }
    glEnd();
}

bool GLWidget::checkSegmentCollision(const QVector3D& start, const QVector3D& end)
{
    if (!m_fixture || !m_fixture->isLoaded()) {
        return false;
    }

    int sampleCount = 10;
    for (int i = 0; i <= sampleCount; ++i) {
        float t = static_cast<float>(i) / sampleCount;
        QVector3D point = start + (end - start) * t;

        float dist = m_fixture->distanceToPoint(point);
        if (dist < m_safetyThreshold) {
            return true;
        }
    }

    return false;
}

void GLWidget::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton || event->button() == Qt::MiddleButton) {
        m_lastMousePos = event->pos();
        m_panning = true;
        setCursor(Qt::ClosedHandCursor);
    }
}

void GLWidget::mouseMoveEvent(QMouseEvent *event)
{
    if (m_panning) {
        QPoint delta = event->pos() - m_lastMousePos;

        float w = width();
        float h = height();
        float aspect = (h > 0) ? (float)w / (float)h : 1.0f;

        float scaleX, scaleY;
        if (w >= h) {
            scaleX = 2.0f * aspect / w;
            scaleY = 2.0f / h;
        } else {
            scaleX = 2.0f / w;
            scaleY = 2.0f / (aspect * h);
        }

        m_offset.setX(m_offset.x() + delta.x() * scaleX);
        m_offset.setY(m_offset.y() - delta.y() * scaleY);

        m_lastMousePos = event->pos();
        update();
    }
}

void GLWidget::wheelEvent(QWheelEvent *event)
{
    float zoomFactor = (event->angleDelta().y() > 0) ? 1.15f : 0.87f;

    float newScale = m_scale * zoomFactor;
    if (newScale < 0.0001f || newScale > 10000.0f) {
        event->accept();
        return;
    }

    QPointF pos = event->position();
    float w = width();
    float h = height();
    float aspect = (h > 0) ? (float)w / (float)h : 1.0f;

    float scaleX, scaleY;
    if (w >= h) {
        scaleX = 2.0f * aspect / w;
        scaleY = 2.0f / h;
    } else {
        scaleX = 2.0f / w;
        scaleY = 2.0f / (aspect * h);
    }

    float worldX = (pos.x() - w / 2.0f) * scaleX - m_offset.x();
    float worldY = -(pos.y() - h / 2.0f) * scaleY - m_offset.y();

    m_scale = newScale;

    m_offset.setX(-worldX + (pos.x() - w / 2.0f) * scaleX * (1.0f / zoomFactor));
    m_offset.setY(-worldY - (pos.y() - h / 2.0f) * scaleY * (1.0f / zoomFactor));

    update();
    event->accept();
}
