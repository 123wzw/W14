#include "stlloader.h"
#include <QFile>
#include <QDataStream>
#include <QTextStream>
#include <QRegularExpression>
#include <QDebug>
#include <cmath>

StlLoader::StlLoader()
    : m_minBounds(0, 0, 0)
    , m_maxBounds(0, 0, 0)
    , m_loaded(false)
{
}

bool StlLoader::loadFile(const QString& filePath)
{
    clear();

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        m_error = QString("Cannot open file: %1").arg(filePath);
        return false;
    }

    QByteArray header = file.peek(80);
    bool isBinary = !header.startsWith("solid");
    file.close();

    bool success;
    if (isBinary) {
        success = loadBinary(filePath);
    } else {
        success = loadAscii(filePath);
    }

    if (success && !m_triangles.isEmpty()) {
        updateBounds();
        m_loaded = true;
    }

    return success;
}

bool StlLoader::loadAscii(const QString& filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        m_error = QString("Cannot open file: %1").arg(filePath);
        return false;
    }

    QTextStream in(&file);
    QString line;
    Triangle currentTri;
    int vertexIndex = 0;
    bool inFacet = false;
    bool inLoop = false;

    QRegularExpression normalRegex("facet\\s+normal\\s+([-+]?[0-9]*\\.?[0-9]+(?:[eE][-+]?[0-9]+)?)\\s+([-+]?[0-9]*\\.?[0-9]+(?:[eE][-+]?[0-9]+)?)\\s+([-+]?[0-9]*\\.?[0-9]+(?:[eE][-+]?[0-9]+)?)");
    QRegularExpression vertexRegex("vertex\\s+([-+]?[0-9]*\\.?[0-9]+(?:[eE][-+]?[0-9]+)?)\\s+([-+]?[0-9]*\\.?[0-9]+(?:[eE][-+]?[0-9]+)?)\\s+([-+]?[0-9]*\\.?[0-9]+(?:[eE][-+]?[0-9]+)?)");

    while (!in.atEnd()) {
        line = in.readLine().trimmed();

        if (line.startsWith("facet normal")) {
            QRegularExpressionMatch match = normalRegex.match(line);
            if (match.hasMatch()) {
                currentTri.normal = QVector3D(
                    match.captured(1).toFloat(),
                    match.captured(2).toFloat(),
                    match.captured(3).toFloat()
                );
            }
            inFacet = true;
            vertexIndex = 0;
        } else if (line.startsWith("outer loop")) {
            inLoop = true;
        } else if (line.startsWith("vertex") && inLoop) {
            QRegularExpressionMatch match = vertexRegex.match(line);
            if (match.hasMatch() && vertexIndex < 3) {
                currentTri.vertices[vertexIndex] = QVector3D(
                    match.captured(1).toFloat(),
                    match.captured(2).toFloat(),
                    match.captured(3).toFloat()
                );
                vertexIndex++;
            }
        } else if (line.startsWith("endloop")) {
            inLoop = false;
        } else if (line.startsWith("endfacet")) {
            if (vertexIndex == 3) {
                m_triangles.append(currentTri);
            }
            inFacet = false;
            vertexIndex = 0;
        }
    }

    file.close();
    return true;
}

bool StlLoader::loadBinary(const QString& filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        m_error = QString("Cannot open file: %1").arg(filePath);
        return false;
    }

    QDataStream in(&file);
    in.setByteOrder(QDataStream::LittleEndian);
    in.setFloatingPointPrecision(QDataStream::SinglePrecision);

    char header[80];
    in.readRawData(header, 80);

    quint32 triangleCount;
    in >> triangleCount;

    if (triangleCount > 10000000) {
        m_error = "Too many triangles";
        file.close();
        return false;
    }

    m_triangles.reserve(triangleCount);

    for (quint32 i = 0; i < triangleCount; ++i) {
        Triangle tri;
        float nx, ny, nz;
        float v1x, v1y, v1z;
        float v2x, v2y, v2z;
        float v3x, v3y, v3z;
        quint16 attr;

        in >> nx >> ny >> nz;
        tri.normal = QVector3D(nx, ny, nz);

        in >> v1x >> v1y >> v1z;
        tri.vertices[0] = QVector3D(v1x, v1y, v1z);

        in >> v2x >> v2y >> v2z;
        tri.vertices[1] = QVector3D(v2x, v2y, v2z);

        in >> v3x >> v3y >> v3z;
        tri.vertices[2] = QVector3D(v3x, v3y, v3z);

        in >> attr;

        m_triangles.append(tri);
    }

    file.close();
    return true;
}

void StlLoader::updateBounds()
{
    if (m_triangles.isEmpty()) return;

    m_minBounds = QVector3D(1e9, 1e9, 1e9);
    m_maxBounds = QVector3D(-1e9, -1e9, -1e9);

    for (const Triangle& tri : m_triangles) {
        for (int i = 0; i < 3; ++i) {
            const QVector3D& v = tri.vertices[i];
            m_minBounds.setX(qMin(m_minBounds.x(), v.x()));
            m_minBounds.setY(qMin(m_minBounds.y(), v.y()));
            m_minBounds.setZ(qMin(m_minBounds.z(), v.z()));
            m_maxBounds.setX(qMax(m_maxBounds.x(), v.x()));
            m_maxBounds.setY(qMax(m_maxBounds.y(), v.y()));
            m_maxBounds.setZ(qMax(m_maxBounds.z(), v.z()));
        }
    }
}

float StlLoader::distanceToPoint(const QVector3D& point) const
{
    if (m_triangles.isEmpty()) {
        return 1e9;
    }

    float minDist = 1e9;

    for (const Triangle& tri : m_triangles) {
        float dist = pointToTriangleDistance(point, tri);
        if (dist < minDist) {
            minDist = dist;
            if (minDist < 0.001f) {
                break;
            }
        }
    }

    return minDist;
}

float StlLoader::pointToTriangleDistance(const QVector3D& p, const Triangle& tri) const
{
    const QVector3D& a = tri.vertices[0];
    const QVector3D& b = tri.vertices[1];
    const QVector3D& c = tri.vertices[2];

    QVector3D ab = b - a;
    QVector3D ac = c - a;
    QVector3D ap = p - a;

    float d1 = QVector3D::dotProduct(ab, ap);
    float d2 = QVector3D::dotProduct(ac, ap);

    if (d1 <= 0.0f && d2 <= 0.0f) {
        return (p - a).length();
    }

    QVector3D bp = p - b;
    float d3 = QVector3D::dotProduct(ab, bp);
    float d4 = QVector3D::dotProduct(ac, bp);

    if (d3 >= 0.0f && d4 <= d3) {
        return (p - b).length();
    }

    float vc = d1 * d4 - d3 * d2;
    if (vc <= 0.0f && d1 >= 0.0f && d3 <= 0.0f) {
        float v = d1 / (d1 - d3);
        QVector3D proj = a + v * ab;
        return (p - proj).length();
    }

    QVector3D cp = p - c;
    float d5 = QVector3D::dotProduct(ab, cp);
    float d6 = QVector3D::dotProduct(ac, cp);

    if (d6 >= 0.0f && d5 <= d6) {
        return (p - c).length();
    }

    float vb = d5 * d2 - d1 * d6;
    if (vb <= 0.0f && d2 >= 0.0f && d6 <= 0.0f) {
        float w = d2 / (d2 - d6);
        QVector3D proj = a + w * ac;
        return (p - proj).length();
    }

    float va = d3 * d6 - d5 * d4;
    if (va <= 0.0f && (d4 - d3) >= 0.0f && (d5 - d6) >= 0.0f) {
        float w = (d4 - d3) / ((d4 - d3) + (d5 - d6));
        QVector3D proj = b + w * (c - b);
        return (p - proj).length();
    }

    float denom = 1.0f / (va + vb + vc);
    float v = vb * denom;
    float w = vc * denom;
    QVector3D proj = a + v * ab + w * ac;

    return (p - proj).length();
}

const QVector<Triangle>& StlLoader::getTriangles() const
{
    return m_triangles;
}

QVector3D StlLoader::getMinBounds() const
{
    return m_minBounds;
}

QVector3D StlLoader::getMaxBounds() const
{
    return m_maxBounds;
}

QString StlLoader::getError() const
{
    return m_error;
}

bool StlLoader::isLoaded() const
{
    return m_loaded;
}

void StlLoader::clear()
{
    m_triangles.clear();
    m_minBounds = QVector3D(0, 0, 0);
    m_maxBounds = QVector3D(0, 0, 0);
    m_error.clear();
    m_loaded = false;
}
