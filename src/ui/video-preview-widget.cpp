#include "video-preview-widget.hpp"
#include "overlay-manager.hpp"
#include <obs-frontend-api.h>
#include <QTimer>
#include <QPainter>
#include <QOpenGLContext>
#include <QOpenGLFunctions>

VideoPreviewWidget::VideoPreviewWidget(QWidget* parent)
    : QOpenGLWidget(parent)
    , overlay_manager(nullptr)
    , refresh_timer(new QTimer(this))
    , program_source(nullptr)
    , display_width(1920)
    , display_height(1080)
    , gl_initialized(false) {
    
    // Set up refresh timer
    refresh_timer->setInterval(33); // ~30 FPS
    connect(refresh_timer, &QTimer::timeout, this, &VideoPreviewWidget::refreshVideo);
    refresh_timer->start();
    
    // Set minimum size
    setMinimumSize(320, 180);
    
    // Enable updates
    setUpdateBehavior(QOpenGLWidget::PartialUpdate);
}

VideoPreviewWidget::~VideoPreviewWidget() {
    if (refresh_timer) {
        refresh_timer->stop();
    }
    
    if (program_source) {
        obs_source_release(program_source);
        program_source = nullptr;
    }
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
    update();
}

void VideoPreviewWidget::initializeGL() {
    gl_initialized = true;
    
    // Set up OpenGL state
    QOpenGLFunctions* gl = QOpenGLContext::currentContext()->functions();
    gl->glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    gl->glEnable(GL_BLEND);
    gl->glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

void VideoPreviewWidget::paintGL() {
    if (!gl_initialized) {
        return;
    }
    
    QOpenGLFunctions* gl = QOpenGLContext::currentContext()->functions();
    
    // Clear the buffer
    gl->glClear(GL_COLOR_BUFFER_BIT);
    
    // Render video source if available
    renderVideoSource();
}

void VideoPreviewWidget::paintEvent(QPaintEvent* event) {
    // First render OpenGL content
    QOpenGLWidget::paintEvent(event);
    
    // Then render overlays using QPainter
    renderOverlays();
}

void VideoPreviewWidget::resizeGL(int width, int height) {
    QOpenGLFunctions* gl = QOpenGLContext::currentContext()->functions();
    gl->glViewport(0, 0, width, height);
}

void VideoPreviewWidget::renderVideoSource() {
    if (!program_source) {
        return;
    }
    
    // Enter OBS graphics context
    obs_enter_graphics();
    
    // Set up viewport for video rendering
    int widget_width = width();
    int widget_height = height();
    
    // Calculate aspect ratio preserving dimensions
    float video_aspect = (float)display_width / (float)display_height;
    float widget_aspect = (float)widget_width / (float)widget_height;
    
    int render_width, render_height;
    int offset_x = 0, offset_y = 0;
    
    if (video_aspect > widget_aspect) {
        // Video is wider than widget
        render_width = widget_width;
        render_height = (int)(widget_width / video_aspect);
        offset_y = (widget_height - render_height) / 2;
    } else {
        // Video is taller than widget
        render_height = widget_height;
        render_width = (int)(widget_height * video_aspect);
        offset_x = (widget_width - render_width) / 2;
    }
    
    // Set viewport for video
    gs_viewport_push();
    gs_projection_push();
    
    struct vec4 clear_color;
    vec4_zero(&clear_color);
    gs_clear(GS_CLEAR_COLOR, &clear_color, 0.0f, 0);
    
    gs_ortho(0.0f, (float)display_width, 0.0f, (float)display_height, -100.0f, 100.0f);
    gs_set_viewport(offset_x, offset_y, render_width, render_height);
    
    // Render the source
    obs_source_video_render(program_source);
    
    gs_projection_pop();
    gs_viewport_pop();
    
    obs_leave_graphics();
}

void VideoPreviewWidget::renderOverlays() {
    if (!overlay_manager) {
        return;
    }
    
    QPainter painter(this);
    overlay_manager->renderOverlays(&painter, size());
}

obs_source_t* VideoPreviewWidget::getCurrentProgramSource() {
    obs_source_t* source = obs_frontend_get_current_scene();
    if (!source) {
        return nullptr;
    }
    
    if (!obs_source_active(source)) {
        obs_source_release(source);
        return nullptr;
    }
    
    return source;
}

void VideoPreviewWidget::updateVideoInfo() {
    struct obs_video_info ovi;
    if (obs_get_video_info(&ovi)) {
        display_width = ovi.base_width;
        display_height = ovi.base_height;
    }
}
