#ifndef STLLOADER_H
#define STLLOADER_H

#include <QString>
#include <QVector>
#include <QVector3D>

struct Triangle
{
    QVector3D normal;
    QVector3D vertices[3];
};

class StlLoader
{
public:
    StlLoader();

    bool loadFile(const QString& filePath);
    const QVector<Triangle>& getTriangles() const;
    QVector3D getMinBounds() const;
    QVector3D getMaxBounds() const;
    QString getError() const;
    bool isLoaded() const;
    void clear();

    float distanceToPoint(const QVector3D& point) const;

private:
    bool loadAscii(const QString& filePath);
    bool loadBinary(const QString& filePath);
    void updateBounds();
    float pointToTriangleDistance(const QVector3D& p, const Triangle& tri) const;

    QVector<Triangle> m_triangles;
    QVector3D m_minBounds;
    QVector3D m_maxBounds;
    QString m_error;
    bool m_loaded;
};

#endif
