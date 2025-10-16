#include "video-preview-widget.hpp"
#include "overlay-manager.hpp"
#include "../stream-monitor-plugin.hpp"
#include <obs-frontend-api.h>
#include <obs.h>
#include <graphics/graphics.h>
#include <obs-module.h>
#include "../plugin-support.h"
#include <QTimer>
#include <QPainter>
#include <QResizeEvent>
#include <QMutexLocker>
#include <QDebug>
#include <QWindow>
#include <QGuiApplication>
#include <QScreen>

#ifdef __APPLE__
#include <objc/objc.h>
#include <objc/runtime.h>
#endif

VideoPreviewWidget::VideoPreviewWidget(QWidget* parent)
    : QWidget(parent)
    , overlay_manager(nullptr)
    , refresh_timer(new QTimer(this))
    , obs_display(nullptr)
    , display_created(false)
    , program_source(nullptr)
    , is_showing_hidden_source(false)
    , display_width(1920)
    , display_height(1080) {
    
    qDebug() << "VideoPreviewWidget: Constructor called";
    
    // Set up refresh timer for source updates and dynamic content
    refresh_timer->setInterval(33); // Refresh at ~30 FPS for smooth dynamic content updates
    connect(refresh_timer, &QTimer::timeout, this, &VideoPreviewWidget::refreshVideo);
    refresh_timer->start();
    
    // Set minimum size
    setMinimumSize(320, 180);
    
    // Set size policy to expand and fill available space
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    
    // Enable automatic background filling
    setAutoFillBackground(true);
    
    // Set background color to black
    QPalette palette = this->palette();
    palette.setColor(QPalette::Window, Qt::black);
    setPalette(palette);
    
    // Set widget attributes for proper native rendering
    setAttribute(Qt::WA_NativeWindow, true);
    setAttribute(Qt::WA_PaintOnScreen, true);
    setAttribute(Qt::WA_OpaquePaintEvent, true);
    
    // Set focus policy to accept focus
    setFocusPolicy(Qt::StrongFocus);
}

VideoPreviewWidget::~VideoPreviewWidget() {
    if (refresh_timer) {
        refresh_timer->stop();
    }
    
    destroyDisplay();
    
    // Clean up showing state for hidden sources
    if (program_source && is_showing_hidden_source) {
        obs_source_dec_showing(program_source);
        is_showing_hidden_source = false;
    }
    
    if (program_source) {
        obs_source_release(program_source);
        program_source = nullptr;
    }
}

void VideoPreviewWidget::shutdown() {
    if (refresh_timer) {
        refresh_timer->stop();
    }
    destroyDisplay();
    
    // Clean up showing state for hidden sources
    if (program_source && is_showing_hidden_source) {
        obs_source_dec_showing(program_source);
        is_showing_hidden_source = false;
    }
    
    if (program_source) {
        obs_source_release(program_source);
        program_source = nullptr;
    }
}

void VideoPreviewWidget::createDisplay() {
    if (display_created || obs_display) {
        qDebug() << "VideoPreviewWidget: Display already created, skipping";
        return;
    }
    
    // Update display dimensions to match current widget size
    display_width = width();
    display_height = height();
    
    qDebug() << "VideoPreviewWidget: Creating display with size" << display_width << "x" << display_height;
    
    // Ensure widget is visible and has a valid size
    if (display_width <= 0 || display_height <= 0) {
        qDebug() << "VideoPreviewWidget: Invalid widget size, delaying display creation";
        return;
    }
    
    // Determine physical size for HiDPI (Retina) displays
    float device_pixel_ratio = 1.0f;
    if (windowHandle()) {
        device_pixel_ratio = windowHandle()->devicePixelRatio();
    } else if (window() && window()->windowHandle()) {
        device_pixel_ratio = window()->windowHandle()->devicePixelRatio();
    } else {
        QScreen* screen = QGuiApplication::primaryScreen();
        if (screen) device_pixel_ratio = screen->devicePixelRatio();
    }
    int phys_cx = (int)std::lround((double)display_width * (double)device_pixel_ratio);
    int phys_cy = (int)std::lround((double)display_height * (double)device_pixel_ratio);
    qDebug() << "VideoPreviewWidget: devicePixelRatio=" << device_pixel_ratio << ", physical size=" << phys_cx << "x" << phys_cy;

    // Set up graphics initialization data
    struct gs_init_data init_data = {};
    init_data.cx = phys_cx;
    init_data.cy = phys_cy;
    init_data.num_backbuffers = 2;
    init_data.format = GS_BGRA;
    init_data.zsformat = GS_ZS_NONE;
    init_data.adapter = 0;
    
#ifdef __APPLE__
    // On macOS, we need to get the NSView properly
    // Make sure the widget has a native window
    if (!testAttribute(Qt::WA_WState_Created)) {
        create();
    }
    
    WId window_id = winId();
    
    if (!window_id) {
        qDebug() << "VideoPreviewWidget: Failed to get window ID";
        return;
    }
    
    qDebug() << "VideoPreviewWidget: Got window ID:" << window_id;
    init_data.window.view = (id)window_id;
#elif defined(_WIN32)
    WId window_id = winId();
    init_data.window.hwnd = reinterpret_cast<HWND>(window_id);
#else
    WId window_id = winId();
    init_data.window.id = window_id;
    init_data.window.display = nullptr;
#endif
    
    // Create the OBS display
    qDebug() << "VideoPreviewWidget: Calling obs_display_create";
    obs_display = obs_display_create(&init_data, 0x000000); // Black background
    
    if (obs_display) {
        qDebug() << "VideoPreviewWidget: Display created successfully";
        // Add draw callback
        obs_display_add_draw_callback(obs_display, drawCallback, this);
        display_created = true;
    } else {
        qDebug() << "VideoPreviewWidget: Failed to create OBS display";
    }
}

void VideoPreviewWidget::destroyDisplay() {
    if (obs_display) {
        obs_display_remove_draw_callback(obs_display, drawCallback, this);
        obs_display_destroy(obs_display);
        obs_display = nullptr;
    }
    display_created = false;
}

void VideoPreviewWidget::drawCallback(void* param, uint32_t cx, uint32_t cy) {
    VideoPreviewWidget* widget = static_cast<VideoPreviewWidget*>(param);
    if (widget) {
        widget->renderScene(cx, cy);
    }
}

void VideoPreviewWidget::renderScene(uint32_t cx, uint32_t cy) {
    // Get current program source
    struct obs_source* source = program_source;
    if (!source) {
        qDebug() << "VideoPreviewWidget: No program source available";
        return;
    }
    
    qDebug() << "VideoPreviewWidget: Rendering scene with size" << cx << "x" << cy;
    
    // Set up viewport
    gs_viewport_push();
    gs_projection_push();
    
    // Set viewport to match display size
    gs_set_viewport(0, 0, cx, cy);
    
    // Set up orthographic projection (standard coordinate system)
    gs_ortho(0.0f, (float)cx, 0.0f, (float)cy, -100.0f, 100.0f);
    
    // Clear the background
    vec4 clear_color;
    vec4_set(&clear_color, 0.0f, 0.0f, 0.0f, 1.0f);
    gs_clear(GS_CLEAR_COLOR, &clear_color, 0.0f, 0);
    
    // Get source dimensions
    uint32_t source_width = obs_source_get_width(source);
    uint32_t source_height = obs_source_get_height(source);
    
    if (source_width > 0 && source_height > 0) {
        // Calculate scaling to fit the widget while maintaining aspect ratio
        float scale_x = (float)cx / (float)source_width;
        float scale_y = (float)cy / (float)source_height;
        
        // Use the smaller scale to maintain aspect ratio
        float scale = std::min(scale_x, scale_y);
        
        // Calculate the actual rendered size
        float rendered_width = (float)source_width * scale;
        float rendered_height = (float)source_height * scale;
        
        // Calculate offsets to center the video
        float offset_x = ((float)cx - rendered_width) / 2.0f;
        float offset_y = ((float)cy - rendered_height) / 2.0f;
        
        qDebug() << "VideoPreviewWidget: Source" << source_width << "x" << source_height 
                 << "Widget" << cx << "x" << cy 
                 << "Scale:" << scale << "Rendered:" << rendered_width << "x" << rendered_height
                 << "Offset:" << offset_x << "," << offset_y;
        
        // Set up transformation matrix with scaling and centering
        gs_matrix_push();
        gs_matrix_scale3f(scale, scale, 1.0f);
        gs_matrix_translate3f(offset_x, offset_y, 0.0f);
        
        // Render the source
        obs_source_video_render(source);
        
        gs_matrix_pop();
    }
    
    // Render source overlays (e.g., browser source) on top
    if (overlay_manager) {
        const QList<OverlayManager::OverlayItem> overlays = overlay_manager->getOverlayList();
        for (const auto& item : overlays) {
            if (!item.visible || item.type != OverlayManager::OverlayType::Source) {
                continue;
            }
            if (item.sourceName.isEmpty() || item.rect.width() <= 0 || item.rect.height() <= 0) {
                continue;
            }
            obs_source_t* ov_src = getSourceByNameIncludingHidden(item.sourceName.toUtf8().constData());
            if (!ov_src) {
                continue;
            }
            uint32_t ov_w = obs_source_get_width(ov_src);
            uint32_t ov_h = obs_source_get_height(ov_src);
            if (ov_w == 0 || ov_h == 0) {
                obs_source_release(ov_src);
                continue;
            }
            // Set transform: place at rect and scale to fit
            float sx = (float)item.rect.width() / (float)ov_w;
            float sy = (float)item.rect.height() / (float)ov_h;
            gs_matrix_push();
            gs_matrix_translate3f((float)item.rect.x(), (float)item.rect.y(), 0.0f);
            gs_matrix_scale3f(sx, sy, 1.0f);
            obs_source_video_render(ov_src);
            gs_matrix_pop();
            obs_source_release(ov_src);
        }
    }
    
    gs_projection_pop();
    gs_viewport_pop();
}

void VideoPreviewWidget::setOverlayManager(OverlayManager* manager) {
    overlay_manager = manager;
    if (overlay_manager) {
        connect(overlay_manager, &OverlayManager::overlaysChanged,
                this, QOverload<>::of(&VideoPreviewWidget::update));
    }
}

void VideoPreviewWidget::setRefreshRate(int fps) {
    if (fps > 0 && fps <= 60) {
        refresh_timer->setInterval(1000 / fps);
    }
}

void VideoPreviewWidget::refreshVideo() {
    // Update program source reference
    obs_source_t* current_source = getCurrentProgramSource();
    if (current_source != program_source) {
        if (program_source) {
            obs_source_release(program_source);
        }
        program_source = current_source;
        if (program_source) {
            program_source = obs_source_get_ref(program_source);
        }
    }
    
    updateVideoInfo();
    
    // Force refresh the OBS display to ensure dynamic content (animations, videos, web pages) updates
    if (obs_display) {
        // Use a more efficient method to trigger display refresh
        obs_display_set_background_color(obs_display, 0x000000);
    }
}

void VideoPreviewWidget::paintEvent(QPaintEvent* event) {
    // Avoid QPainter usage if paint engine is unavailable (e.g., during shutdown or WA_PaintOnScreen)
    if (!paintEngine()) {
        return;
    }
    
    // The OBS display handles rendering; we only draw simple placeholders/overlays when safe
    QPainter painter(this);
    
    // Fill background with black in case display isn't ready
    painter.fillRect(event->rect(), Qt::black);
    
    // Draw status text if display isn't created
    if (!display_created) {
        painter.setPen(Qt::white);
        painter.drawText(rect(), Qt::AlignCenter, "Initializing video display...");
    }
    
    // Render overlays (no-op if OverlayManager doesn't draw)
    renderOverlays(&painter);
}

void VideoPreviewWidget::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    
    // Update display dimensions
    display_width = event->size().width();
    display_height = event->size().height();
    
    qDebug() << "VideoPreviewWidget: Resize event - new size:" << display_width << "x" << display_height;
    
    // Resize the OBS display if it exists
    if (obs_display) {
        // Determine physical size for HiDPI (Retina) displays
        float device_pixel_ratio = 1.0f;
        if (windowHandle()) {
            device_pixel_ratio = windowHandle()->devicePixelRatio();
        } else if (window() && window()->windowHandle()) {
            device_pixel_ratio = window()->windowHandle()->devicePixelRatio();
        } else {
            QScreen* screen = QGuiApplication::primaryScreen();
            if (screen) device_pixel_ratio = screen->devicePixelRatio();
        }
        int phys_cx = (int)std::lround((double)display_width * (double)device_pixel_ratio);
        int phys_cy = (int)std::lround((double)display_height * (double)device_pixel_ratio);
        qDebug() << "VideoPreviewWidget: Resizing OBS display to (physical)" << phys_cx << "x" << phys_cy << ", dpr=" << device_pixel_ratio;
        obs_display_resize(obs_display, phys_cx, phys_cy);
        
        // Force a refresh after resize
        QTimer::singleShot(10, this, [this]() {
            if (obs_display) {
                // Trigger a redraw
                update();
            }
        });
    }
}

void VideoPreviewWidget::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    
    qDebug() << "VideoPreviewWidget: showEvent called";
    qDebug() << "  Widget size:" << size();
    qDebug() << "  Widget geometry:" << geometry();
    qDebug() << "  Widget rect:" << rect();
    qDebug() << "  Widget minimum size:" << minimumSize();
    qDebug() << "  Widget maximum size:" << maximumSize();
    qDebug() << "  Widget size policy:" << sizePolicy().horizontalPolicy() << sizePolicy().verticalPolicy();
    
    if (parentWidget()) {
        qDebug() << "  Parent size:" << parentWidget()->size();
        qDebug() << "  Parent geometry:" << parentWidget()->geometry();
    }
    
    // Create display when widget becomes visible
    createDisplay();
}

void VideoPreviewWidget::hideEvent(QHideEvent* event) {
    QWidget::hideEvent(event);
    
    // Optionally destroy display when widget is hidden to save resources
    // destroyDisplay();
}

void VideoPreviewWidget::renderOverlays(QPainter* painter) {
    Q_UNUSED(painter);  // Suppress unused parameter warning
    
    if (!overlay_manager) {
        return;
    }
    
    // Render overlays on top of video
    // Implementation depends on OverlayManager
}

struct obs_source* VideoPreviewWidget::getCurrentProgramSource() {
    // Get the current program source from OBS
    if (StreamMonitorPlugin::isQuitting()) {
        obs_log(LOG_INFO, "[obs-replay] VideoPreviewWidget: Skipping getCurrentProgramSource due to quitting");
        return nullptr;
    }
    return obs_frontend_get_current_scene();
}

void VideoPreviewWidget::updateVideoInfo() {
    if (!program_source) {
        return;
    }
    
    // Update video dimensions from source
    uint32_t width = obs_source_get_width(program_source);
    uint32_t height = obs_source_get_height(program_source);
    
    if (width > 0 && height > 0) {
        display_width = width;
        display_height = height;
    }
}

// Callback data structure for source enumeration
struct SourceEnumData {
    const char* target_name;
    obs_source_t** result;
};

// Static callback function for obs_enum_sources
static bool enum_sources_callback(void* param, obs_source_t* source) {
    SourceEnumData* data = static_cast<SourceEnumData*>(param);
    
    const char* source_name = obs_source_get_name(source);
    if (source_name && strcmp(source_name, data->target_name) == 0) {
        // Found the source, get reference and store it
        *(data->result) = obs_source_get_ref(source);
        return false; // Stop enumeration
    }
    return true; // Continue enumeration
}

struct obs_source* VideoPreviewWidget::getSourceByNameIncludingHidden(const char* name) {
    if (!name || StreamMonitorPlugin::isQuitting()) {
        return nullptr;
    }
    
    struct obs_source* found_source = nullptr;
    
    // Prepare callback data
    SourceEnumData callback_data = { name, &found_source };
    
    // Enumerate all sources including hidden ones
    obs_enum_sources(enum_sources_callback, &callback_data);
    
    return found_source;
}

void VideoPreviewWidget::setSourceByName(const char* sourceName) {
    if (StreamMonitorPlugin::isQuitting()) {
        return;
    }
    
    // Clean up current source showing state if it's a hidden source
    if (program_source && is_showing_hidden_source) {
        obs_source_dec_showing(program_source);
        is_showing_hidden_source = false;
    }
    
    // Release current source
    if (program_source) {
        obs_source_release(program_source);
        program_source = nullptr;
    }
    
    if (!sourceName) {
        // If no source name provided, revert to current scene
        program_source = getCurrentProgramSource();
        if (program_source) {
            program_source = obs_source_get_ref(program_source);
        }
        return;
    }
    
    // Try to get the source by name (including hidden sources)
    program_source = getSourceByNameIncludingHidden(sourceName);
    
    if (program_source) {
        // Check if this is a hidden source by comparing with current scene
        obs_source_t* current_scene = getCurrentProgramSource();
        bool is_hidden = (current_scene != program_source);
        
        if (is_hidden) {
            // For hidden sources, increment showing state to enable dynamic content
            obs_source_inc_showing(program_source);
            is_showing_hidden_source = true;
            qDebug() << "VideoPreviewWidget: Enabled showing state for hidden source:" << sourceName;
        }
        
        if (current_scene) {
            obs_source_release(current_scene);
        }
        
        updateVideoInfo();
        qDebug() << "VideoPreviewWidget: Set source to:" << sourceName << "(hidden:" << is_hidden << ")";
    } else {
        qDebug() << "VideoPreviewWidget: Failed to find source:" << sourceName;
    }
}
