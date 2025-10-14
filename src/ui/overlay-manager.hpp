#pragma once

#include <QObject>
#include <QMap>
#include <QString>
#include <QPoint>
#include <QColor>
#include <QFont>
#include <QSize>
#include <QPainter>

/**
 * Manages overlay items that can be rendered on top of video content
 * Handles configuration, positioning, and rendering of text overlays
 */
class OverlayManager : public QObject {
    Q_OBJECT
    
public:
    struct OverlayItem {
        QString id;
        QString content;
        QPoint position;
        QColor color;
        int fontSize;
        bool visible;
        
        OverlayItem() : position(10, 10), color(Qt::white), fontSize(16), visible(true) {}
    };
    
    explicit OverlayManager(QObject* parent = nullptr);
    ~OverlayManager();
    
    // Overlay management
    void addOverlay(const OverlayItem& item);
    void removeOverlay(const QString& id);
    void updateOverlay(const QString& id, const OverlayItem& item);
    OverlayItem getOverlay(const QString& id) const;
    QStringList getOverlayIds() const;
    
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
