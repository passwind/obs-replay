#include "stream-monitor-dock.hpp"
#include "video-preview-widget.hpp"
#include "overlay-manager.hpp"
#include "config-dialog.hpp"
#include <obs-frontend-api.h>
#include <obs-module.h>
#include "../plugin-support.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QTimer>
#include <QLabel>
#include <QComboBox>
#include <QDateTime>

#include "moc_stream-monitor-dock.cpp"

StreamMonitorDock::StreamMonitorDock(QWidget* parent)
    : QDockWidget("Stream Monitor", parent)
    , video_widget(nullptr)
    , overlay_manager(nullptr)
    , config_dialog(nullptr)
    , central_widget(nullptr)
    , status_timer(new QTimer(this)) {
    obs_log(LOG_INFO, "[obs-replay] StreamMonitorDock ctor this=%p", (void*)this);
    
    setupUI();
    setupConnections();
    
    // Start status update timer
    status_timer->setInterval(1000); // Update every second
    status_timer->start();
}

StreamMonitorDock::~StreamMonitorDock() {
    obs_log(LOG_INFO, "[obs-replay] StreamMonitorDock dtor this=%p, video_widget=%p, overlay_manager=%p", (void*)this, (void*)video_widget, (void*)overlay_manager);
    if (config_dialog) {
        config_dialog->deleteLater();
    }
    
    if (status_timer) {
        status_timer->stop();
    }
    obs_log(LOG_INFO, "[obs-replay] StreamMonitorDock dtor finished");
}

void StreamMonitorDock::shutdown() {
    obs_log(LOG_INFO, "[obs-replay] StreamMonitorDock::shutdown this=%p, status_timer=%p, video_widget=%p", (void*)this, (void*)status_timer, (void*)video_widget);
    if (status_timer) {
        status_timer->stop();
    }
    if (video_widget) {
        obs_log(LOG_INFO, "[obs-replay] Calling VideoPreviewWidget::shutdown() from Dock");
        video_widget->shutdown();
    }
    obs_log(LOG_INFO, "[obs-replay] StreamMonitorDock::shutdown completed");
}

void StreamMonitorDock::setupUI() {
    // Create central widget
    central_widget = new QWidget();
    setWidget(central_widget);
    
    // Create main layout
    main_layout = new QVBoxLayout(central_widget);
    main_layout->setContentsMargins(4, 4, 4, 4);
    main_layout->setSpacing(4);
    
    // Create overlay manager
    overlay_manager = new OverlayManager(this);
    
    // Create video widget
    video_widget = new VideoPreviewWidget();
    video_widget->setOverlayManager(overlay_manager);
    main_layout->addWidget(video_widget, 1); // Give it most of the space
    
    // Create controls layout
    controls_layout = new QHBoxLayout();
    controls_layout->setContentsMargins(0, 0, 0, 0);
    controls_layout->setSpacing(4);
    
    // Create source selection combo box
    source_combo = new QComboBox();
    source_combo->setToolTip("Select source to preview (including hidden sources)");
    source_combo->setMinimumWidth(150);
    
    // Create control buttons
    config_button = new QPushButton("Settings");
    config_button->setMaximumWidth(80);
    config_button->setToolTip("Configure overlay settings");
    
    refresh_button = new QPushButton("Refresh");
    refresh_button->setMaximumWidth(80);
    refresh_button->setToolTip("Manually refresh video");
    
    // Create status label
    status_label = new QLabel("Ready");
    status_label->setStyleSheet("QLabel { color: #888; font-size: 11px; }");
    
    // Add controls to layout
    controls_layout->addWidget(source_combo);
    controls_layout->addWidget(config_button);
    controls_layout->addWidget(refresh_button);
    controls_layout->addStretch();
    controls_layout->addWidget(status_label);
    
    main_layout->addLayout(controls_layout);
    
    // Set dock properties
    setAllowedAreas(Qt::AllDockWidgetAreas);
    setFeatures(QDockWidget::DockWidgetMovable | 
                QDockWidget::DockWidgetFloatable | 
                QDockWidget::DockWidgetClosable);
    
    // Set minimum size
    setMinimumSize(320, 240);
    
    // Initialize source list
    updateSourceList();
}

void StreamMonitorDock::setupConnections() {
    connect(config_button, &QPushButton::clicked, this, &StreamMonitorDock::onConfigButtonClicked);
    connect(refresh_button, &QPushButton::clicked, [this]() {
        updateSourceList();
        video_widget->refreshVideo();
    });
    connect(status_timer, &QTimer::timeout, this, &StreamMonitorDock::updateStreamStatus);
    connect(source_combo, QOverload<int>::of(&QComboBox::currentIndexChanged), 
            this, &StreamMonitorDock::onSourceSelectionChanged);
    
    // Connect overlay manager changes to video widget updates
    connect(overlay_manager, &OverlayManager::overlaysChanged,
            video_widget, QOverload<>::of(&VideoPreviewWidget::update));
}

void StreamMonitorDock::onConfigButtonClicked() {
    if (!config_dialog) {
        config_dialog = new ConfigDialog(overlay_manager, this);
    }
    
    config_dialog->show();
    config_dialog->raise();
    config_dialog->activateWindow();
}

void StreamMonitorDock::onRefreshTimer() {
    updateStreamStatus();
}

void StreamMonitorDock::updateStreamStatus() {
    updateStatusDisplay();
    
    // Update time overlay if it exists
    QString time_str = QDateTime::currentDateTime().toString("hh:mm:ss");
    OverlayManager::OverlayItem time_overlay = overlay_manager->getOverlay("time");
    if (!time_overlay.id.isEmpty()) {
        time_overlay.content = time_str;
        overlay_manager->updateOverlay("time", time_overlay);
    }
    
    // Update status overlay based on streaming state
    bool streaming = obs_frontend_streaming_active();
    bool recording = obs_frontend_recording_active();
    
    OverlayManager::OverlayItem status_overlay = overlay_manager->getOverlay("status");
    if (!status_overlay.id.isEmpty()) {
        if (streaming && recording) {
            status_overlay.content = "LIVE + REC";
            status_overlay.color = QColor(255, 165, 0); // Orange
        } else if (streaming) {
            status_overlay.content = "LIVE";
            status_overlay.color = QColor(255, 0, 0); // Red
        } else if (recording) {
            status_overlay.content = "REC";
            status_overlay.color = QColor(255, 255, 0); // Yellow
        } else {
            status_overlay.content = "READY";
            status_overlay.color = QColor(128, 128, 128); // Gray
        }
        overlay_manager->updateOverlay("status", status_overlay);
    }
}

void StreamMonitorDock::updateStatusDisplay() {
    bool streaming = obs_frontend_streaming_active();
    bool recording = obs_frontend_recording_active();
    
    QString status_text;
    if (streaming && recording) {
        status_text = "Streaming + Recording";
    } else if (streaming) {
        status_text = "Streaming";
    } else if (recording) {
        status_text = "Recording";
    } else {
        status_text = "Ready";
    }
    
    status_label->setText(status_text);
}

void StreamMonitorDock::updateSourceList() {
    if (!source_combo) return;
    
    // Clear existing items
    source_combo->clear();
    
    // Add default option for current scene
    source_combo->addItem("Current Scene", QString(""));
    
    // Enumerate all sources (including hidden ones)
    auto enum_sources = [](void* param, obs_source_t* source) -> bool {
        QComboBox* combo = static_cast<QComboBox*>(param);
        const char* name = obs_source_get_name(source);
        const char* id = obs_source_get_id(source);
        
        if (!name || !id) {
            return true; // Continue enumeration
        }
        
        // Skip scene sources but include all other types
        if (strcmp(id, "scene") == 0) {
            return true; // Continue enumeration
        }
        
        // Add source to combo box
        QString source_name = QString::fromUtf8(name);
        QString source_id = QString::fromUtf8(id);
        QString display_text = QString("%1 (%2)").arg(source_name, source_id);
        
        combo->addItem(display_text, source_name);
        return true; // Continue enumeration
    };
    
    obs_enum_sources(enum_sources, source_combo);
    
    // Also try to enumerate sources from current scene
    obs_source_t* current_scene = obs_frontend_get_current_scene();
    if (current_scene) {
        obs_scene_t* scene = obs_scene_from_source(current_scene);
        if (scene) {
            auto enum_scene_items = [](obs_scene_t* /*scene*/, obs_sceneitem_t* item, void* param) -> bool {
                QComboBox* combo = static_cast<QComboBox*>(param);
                obs_source_t* source = obs_sceneitem_get_source(item);
                
                if (source) {
                    const char* name = obs_source_get_name(source);
                    const char* id = obs_source_get_id(source);
                    
                    if (name && id) {
                        QString source_name = QString::fromUtf8(name);
                        QString source_id = QString::fromUtf8(id);
                        QString display_text = QString("%1 (%2)").arg(source_name, source_id);
                        
                        // Check if already added to avoid duplicates
                        bool already_exists = false;
                        for (int i = 0; i < combo->count(); ++i) {
                            if (combo->itemData(i).toString() == source_name) {
                                already_exists = true;
                                break;
                            }
                        }
                        
                        if (!already_exists) {
                            combo->addItem(display_text, source_name);
                        }
                    }
                }
                return true; // Continue enumeration
            };
            
            obs_scene_enum_items(scene, enum_scene_items, source_combo);
        }
        obs_source_release(current_scene);
    }
}

void StreamMonitorDock::onSourceSelectionChanged() {
    if (!source_combo || !video_widget) return;
    
    QString selected_source = source_combo->currentData().toString();
    
    if (selected_source.isEmpty()) {
        // Switch back to current scene
        video_widget->refreshVideo();
    } else {
        // Set specific source by name
        video_widget->setSourceByName(selected_source.toUtf8().constData());
    }
}
