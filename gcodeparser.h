#ifndef GCODEPARSER_H
#define GCODEPARSER_H

#include <QString>
#include <QVector>
#include <QVector3D>
#include <QTextStream>

struct PathSegment
{
    enum Type { Line, Arc } type;
    QVector3D start;
    QVector3D end;
    QVector3D center;
    bool clockwise;
    float feedrate;
};

class GCodeParser
{
public:
    GCodeParser();

    bool parseFile(const QString& filePath);
    const QVector<PathSegment>& getSegments() const;
    QVector3D getMinBounds() const;
    QVector3D getMaxBounds() const;
    QString getError() const;

private:
    void parseLine(const QString& line);
    void processCommand();
    void addLineSegment(const QVector3D& end);
    void addArcSegment(const QVector3D& end, const QVector3D& center, bool clockwise);
    void updateBounds(const QVector3D& point);

    QVector<PathSegment> m_segments;
    QVector3D m_currentPos;
    QVector3D m_minBounds;
    QVector3D m_maxBounds;
    float m_currentFeedrate;
    int m_currentGCode;
    bool m_absoluteMode;
    QString m_error;
};

#endif
