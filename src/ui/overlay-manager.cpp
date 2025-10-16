#include "overlay-manager.hpp"
#include <obs-frontend-api.h>
#include <util/config-file.h>
#include <QtGui/QPainter>
#include <QtGui/QFontMetrics>
#include "stream-monitor-plugin.hpp"

#include "moc_overlay-manager.cpp"

OverlayManager::OverlayManager(QObject* parent) 
    : QObject(parent) {
    default_font = QFont("Arial", 16);
    setupDefaultOverlays();
    loadConfig();
}

OverlayManager::~OverlayManager() {
    // Avoid frontend API calls during OBS shutdown
    if (StreamMonitorPlugin::isQuitting()) {
        return;
    }
    saveConfig();
}

void OverlayManager::addOverlay(const OverlayItem& item) {
    overlays[item.id] = item;
    emit overlaysChanged();
}

void OverlayManager::removeOverlay(const QString& id) {
    if (overlays.remove(id) > 0) {
        emit overlaysChanged();
    }
}

void OverlayManager::updateOverlay(const QString& id, const OverlayItem& item) {
    if (overlays.contains(id)) {
        overlays[id] = item;
        emit overlaysChanged();
    }
}

OverlayManager::OverlayItem OverlayManager::getOverlay(const QString& id) const {
    return overlays.value(id);
}

QStringList OverlayManager::getOverlayIds() const {
    return overlays.keys();
}

void OverlayManager::renderOverlays(QPainter* painter, const QSize& targetSize) {
    if (!painter || targetSize.isEmpty()) {
        return;
    }
    
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setRenderHint(QPainter::TextAntialiasing, true);
    
    for (const auto& overlay : overlays) {
        if (!overlay.visible) {
            continue;
        }
        // Only draw text overlays via QPainter here; source overlays are rendered in OBS pipeline
        if (overlay.type != OverlayType::Text) {
            continue;
        }
        
        QFont font = getFontForOverlay(overlay);
        painter->setFont(font);
        painter->setPen(overlay.color);
        
        // Calculate text position relative to target size
        QPoint position = overlay.position;
        if (position.x() < 0) position.setX(targetSize.width() + position.x());
        if (position.y() < 0) position.setY(targetSize.height() + position.y());
        
        // Draw text with background for better visibility
        QFontMetrics metrics(font);
        QRect textRect = metrics.boundingRect(overlay.content);
        textRect.moveTopLeft(position);
        
        // Draw semi-transparent background
        painter->fillRect(textRect.adjusted(-4, -2, 4, 2), 
                         QColor(0, 0, 0, 128));
        
        // Draw text
        painter->drawText(position, overlay.content);
    }
}

void OverlayManager::loadConfig() {
    config_t* config = obs_frontend_get_profile_config();
    if (!config) return;
    
    // Load overlay count
    int64_t overlay_count = config_get_int(config, "stream_monitor", "overlay_count");
    
    for (int i = 0; i < overlay_count; i++) {
        QString section = QString("stream_monitor_overlay_%1").arg(i);
        
        OverlayItem item;
        item.id = config_get_string(config, section.toUtf8().constData(), "id");
        // Type: default to text
        QString typeStr = config_get_string(config, section.toUtf8().constData(), "type");
        if (typeStr.compare("source", Qt::CaseInsensitive) == 0) {
            item.type = OverlayType::Source;
        } else {
            item.type = OverlayType::Text;
        }
        item.visible = config_get_bool(config, section.toUtf8().constData(), "visible");

        if (item.type == OverlayType::Text) {
            item.content = config_get_string(config, section.toUtf8().constData(), "content");
            item.position.setX(config_get_int(config, section.toUtf8().constData(), "position_x"));
            item.position.setY(config_get_int(config, section.toUtf8().constData(), "position_y"));
            item.fontSize = config_get_int(config, section.toUtf8().constData(), "font_size");
            // Parse color from hex string
            QString colorStr = config_get_string(config, section.toUtf8().constData(), "color");
            if (!colorStr.isEmpty()) {
                item.color = QColor(colorStr);
            }
        } else {
            item.sourceName = config_get_string(config, section.toUtf8().constData(), "source_name");
            int x = (int)config_get_int(config, section.toUtf8().constData(), "rect_x");
            int y = (int)config_get_int(config, section.toUtf8().constData(), "rect_y");
            int w = (int)config_get_int(config, section.toUtf8().constData(), "rect_w");
            int h = (int)config_get_int(config, section.toUtf8().constData(), "rect_h");
            item.rect = QRect(x, y, w, h);
        }
        
        if (!item.id.isEmpty()) {
            overlays[item.id] = item;
        }
    }
}

void OverlayManager::saveConfig() {
    config_t* config = obs_frontend_get_profile_config();
    if (!config) return;
    
    // Save overlay count
    config_set_int(config, "stream_monitor", "overlay_count", overlays.size());
    
    int index = 0;
    for (const auto& overlay : overlays) {
        QString section = QString("stream_monitor_overlay_%1").arg(index);
        
        config_set_string(config, section.toUtf8().constData(), "id", overlay.id.toUtf8().constData());
        config_set_bool(config, section.toUtf8().constData(), "visible", overlay.visible);
        // Type
        const char* typeStr = overlay.type == OverlayType::Source ? "source" : "text";
        config_set_string(config, section.toUtf8().constData(), "type", typeStr);
        if (overlay.type == OverlayType::Text) {
            config_set_string(config, section.toUtf8().constData(), "content", overlay.content.toUtf8().constData());
            config_set_int(config, section.toUtf8().constData(), "position_x", overlay.position.x());
            config_set_int(config, section.toUtf8().constData(), "position_y", overlay.position.y());
            config_set_int(config, section.toUtf8().constData(), "font_size", overlay.fontSize);
            config_set_string(config, section.toUtf8().constData(), "color", overlay.color.name().toUtf8().constData());
        } else {
            config_set_string(config, section.toUtf8().constData(), "source_name", overlay.sourceName.toUtf8().constData());
            config_set_int(config, section.toUtf8().constData(), "rect_x", overlay.rect.x());
            config_set_int(config, section.toUtf8().constData(), "rect_y", overlay.rect.y());
            config_set_int(config, section.toUtf8().constData(), "rect_w", overlay.rect.width());
            config_set_int(config, section.toUtf8().constData(), "rect_h", overlay.rect.height());
        }
        
        index++;
    }
    
    config_save(config);
}

void OverlayManager::setupDefaultOverlays() {
    OverlayItem statusOverlay;
    statusOverlay.id = "status";
    statusOverlay.content = "LIVE";
    statusOverlay.position = QPoint(10, 10);
    statusOverlay.color = QColor(255, 0, 0);
    statusOverlay.fontSize = 18;
    statusOverlay.visible = true;
    
    overlays[statusOverlay.id] = statusOverlay;
    
    OverlayItem timeOverlay;
    timeOverlay.id = "time";
    timeOverlay.content = "00:00:00";
    timeOverlay.position = QPoint(-100, 10);
    timeOverlay.color = QColor(255, 255, 255);
    timeOverlay.fontSize = 16;
    timeOverlay.visible = true;
    
    overlays[timeOverlay.id] = timeOverlay;
}

QFont OverlayManager::getFontForOverlay(const OverlayItem& item) const {
    QFont font = default_font;
    font.setPointSize(item.fontSize);
    font.setBold(true);
    return font;
}

QList<OverlayManager::OverlayItem> OverlayManager::getOverlayList() const {
    return overlays.values();
}
