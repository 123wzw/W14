#include "gcodeparser.h"
#include <QFile>
#include <QTextStream>
#include <QRegularExpression>
#include <QDebug>

GCodeParser::GCodeParser()
    : m_currentPos(0, 0, 0)
    , m_minBounds(0, 0, 0)
    , m_maxBounds(0, 0, 0)
    , m_currentFeedrate(100.0f)
    , m_currentGCode(0)
    , m_absoluteMode(true)
{
}

bool GCodeParser::parseFile(const QString& filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        m_error = QString("Cannot open file: %1").arg(filePath);
        return false;
    }

    m_segments.clear();
    m_currentPos = QVector3D(0, 0, 0);
    m_minBounds = QVector3D(1e9, 1e9, 1e9);
    m_maxBounds = QVector3D(-1e9, -1e9, -1e9);
    m_currentFeedrate = 100.0f;
    m_currentGCode = 0;
    m_absoluteMode = true;
    m_error.clear();

    QTextStream in(&file);
    int lineNumber = 0;

    while (!in.atEnd()) {
        QString line = in.readLine();
        lineNumber++;
        line = line.trimmed();

        if (line.isEmpty() || line.startsWith(';') || line.startsWith('(')) {
            continue;
        }

        int commentStart = line.indexOf(';');
        if (commentStart > 0) {
            line = line.left(commentStart).trimmed();
        }

        parseLine(line);
    }

    file.close();
    return true;
}

void GCodeParser::parseLine(const QString& line)
{
    QStringList tokens = line.split(QRegularExpression("\\s+"), QString::SkipEmptyParts);

    float x = m_currentPos.x();
    float y = m_currentPos.y();
    float z = m_currentPos.z();
    float i = 0, j = 0, k = 0;
    float f = m_currentFeedrate;
    bool hasX = false, hasY = false, hasZ = false;
    bool hasI = false, hasJ = false, hasK = false;
    bool hasMotion = false;

    for (const QString& token : tokens) {
        if (token.isEmpty()) continue;

        if (token.startsWith('#')) {
            continue;
        }

        QChar code = token[0].toUpper();
        QString valueStr = token.mid(1);

        if (valueStr.isEmpty()) {
            continue;
        }

        bool ok;
        double value = valueStr.toDouble(&ok);

        if (!ok) continue;

        switch (code.unicode()) {
        case 'G':
            m_currentGCode = static_cast<int>(value);
            break;
        case 'X':
            x = static_cast<float>(value);
            hasX = true;
            hasMotion = true;
            break;
        case 'Y':
            y = static_cast<float>(value);
            hasY = true;
            hasMotion = true;
            break;
        case 'Z':
            z = static_cast<float>(value);
            hasZ = true;
            hasMotion = true;
            break;
        case 'I':
            i = static_cast<float>(value);
            hasI = true;
            break;
        case 'J':
            j = static_cast<float>(value);
            hasJ = true;
            break;
        case 'K':
            k = static_cast<float>(value);
            hasK = true;
            break;
        case 'F':
            f = static_cast<float>(value);
            m_currentFeedrate = f;
            break;
        case 'M':
        case 'S':
        case 'T':
        case 'P':
        case 'O':
        case 'N':
        case 'H':
        case 'D':
        case 'L':
        case 'R':
        case 'E':
        case 'A':
        case 'B':
        case 'C':
            break;
        default:
            break;
        }
    }

    QVector3D targetPos;
    if (m_absoluteMode) {
        targetPos = QVector3D(
            hasX ? x : m_currentPos.x(),
            hasY ? y : m_currentPos.y(),
            hasZ ? z : m_currentPos.z()
        );
    } else {
        targetPos = QVector3D(
            m_currentPos.x() + (hasX ? x : 0),
            m_currentPos.y() + (hasY ? y : 0),
            m_currentPos.z() + (hasZ ? z : 0)
        );
    }

    switch (m_currentGCode) {
    case 0:
    case 1:
        if (targetPos != m_currentPos) {
            addLineSegment(targetPos);
        }
        break;
    case 2:
    case 3: {
        if (!hasI && !hasJ && !hasK) {
            if (targetPos != m_currentPos) {
                addLineSegment(targetPos);
            }
            break;
        }
        QVector3D center;
        center = QVector3D(m_currentPos.x() + i, m_currentPos.y() + j, m_currentPos.z() + k);
        addArcSegment(targetPos, center, m_currentGCode == 2);
        break;
    }
    case 90:
        m_absoluteMode = true;
        break;
    case 91:
        m_absoluteMode = false;
        break;
    default:
        break;
    }
}

void GCodeParser::addLineSegment(const QVector3D& end)
{
    PathSegment segment;
    segment.type = PathSegment::Line;
    segment.start = m_currentPos;
    segment.end = end;
    segment.feedrate = m_currentFeedrate;

    m_segments.append(segment);
    updateBounds(end);
    m_currentPos = end;
}

void GCodeParser::addArcSegment(const QVector3D& end, const QVector3D& center, bool clockwise)
{
    PathSegment segment;
    segment.type = PathSegment::Arc;
    segment.start = m_currentPos;
    segment.end = end;
    segment.center = center;
    segment.clockwise = clockwise;
    segment.feedrate = m_currentFeedrate;

    m_segments.append(segment);
    updateBounds(end);
    m_currentPos = end;
}

void GCodeParser::updateBounds(const QVector3D& point)
{
    m_minBounds.setX(qMin(m_minBounds.x(), point.x()));
    m_minBounds.setY(qMin(m_minBounds.y(), point.y()));
    m_minBounds.setZ(qMin(m_minBounds.z(), point.z()));
    m_maxBounds.setX(qMax(m_maxBounds.x(), point.x()));
    m_maxBounds.setY(qMax(m_maxBounds.y(), point.y()));
    m_maxBounds.setZ(qMax(m_maxBounds.z(), point.z()));
}

const QVector<PathSegment>& GCodeParser::getSegments() const
{
    return m_segments;
}

QVector3D GCodeParser::getMinBounds() const
{
    if (m_segments.isEmpty()) {
        return QVector3D(-100, -100, -100);
    }
    return m_minBounds;
}

QVector3D GCodeParser::getMaxBounds() const
{
    if (m_segments.isEmpty()) {
        return QVector3D(100, 100, 100);
    }
    return m_maxBounds;
}

QString GCodeParser::getError() const
{
    return m_error;
}
