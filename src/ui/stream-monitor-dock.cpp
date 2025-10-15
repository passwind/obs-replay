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
#include <QLabel>
#include <QTimer>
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
}

void StreamMonitorDock::setupConnections() {
    connect(config_button, &QPushButton::clicked, this, &StreamMonitorDock::onConfigButtonClicked);
    connect(refresh_button, &QPushButton::clicked, video_widget, &VideoPreviewWidget::refreshVideo);
    connect(status_timer, &QTimer::timeout, this, &StreamMonitorDock::updateStreamStatus);
    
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
