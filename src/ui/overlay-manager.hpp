#pragma once

#include <QtCore/QObject>
#include <QtCore/QMap>
#include <QtCore/QString>
#include <QtCore/QPoint>
#include <QtCore/QSize>
#include <QtCore/QRect>
#include <QtGui/QColor>
#include <QtGui/QFont>

/**
 * Manages overlay items that can be rendered on top of video content
 * Handles configuration, positioning, and rendering of text overlays
 */
class QPainter;

class OverlayManager : public QObject {
    Q_OBJECT
    
public:
    enum class OverlayType { Text, Source };

    struct OverlayItem {
        QString id;
        OverlayType type = OverlayType::Text;
        // Text overlay fields
        QString content;
        QPoint position;
        QColor color;
        int fontSize;
        // Source overlay fields
        QString sourceName;
        QRect rect;  // x, y, width, height
        // Common
        bool visible;
        
        OverlayItem() : type(OverlayType::Text), position(10, 10), color(Qt::white), fontSize(16), rect(0,0,0,0), visible(true) {}
    };
    
    explicit OverlayManager(QObject* parent = nullptr);
    ~OverlayManager();
    
    // Overlay management
    void addOverlay(const OverlayItem& item);
    void removeOverlay(const QString& id);
    void updateOverlay(const QString& id, const OverlayItem& item);
    OverlayItem getOverlay(const QString& id) const;
    QStringList getOverlayIds() const;
    QList<OverlayItem> getOverlayList() const;
    
    // Rendering
    void renderOverlays(QPainter* painter, const QSize& targetSize);
    
    // Configuration
    void loadConfig();
    void saveConfig();
    void setupDefaultOverlays();
    
signals:
    void overlaysChanged();
    
private:
    QMap<QString, OverlayItem> overlays;
    QFont default_font;
    
    QFont getFontForOverlay(const OverlayItem& item) const;
};
