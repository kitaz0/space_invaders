#pragma once

#include "input_state.h"
#include "state_base.h"
#include "state_stack.h"

#include <memory>

namespace VideoCore {

class RenderTarget;

} // namespace VideoCore

class VideoBackend;

class SceneNode;

namespace Core {

class LayerFactory;

// Dependencies supplied by the application
struct LayerDependencies {
    VideoBackend* const videoBackend;
    InputState* const inputState;
    StateStack<LayerBase>* const layerStack;
    LayerFactory* const layerFactory;
};

class LayerBase : public StateBase {
  public:
    LayerBase(const LayerDependencies& deps) : m_deps(deps) {}

    virtual void render() = 0;

    virtual void onEnter() override = 0;
    virtual void onExit() override = 0;

    virtual void onUpdate(double dt) override = 0;
    virtual void onEvent(Event& event) override = 0;
    virtual const char* toString() const override = 0;

    /**
     * Evaluate if this function is actually needed in here...
     */
    [[nodiscard]] virtual VideoCore::RenderTarget* const getRenderTarget() const = 0;

  protected:
    LayerDependencies m_deps;
};

class LayerFactory {
  public:
    LayerFactory(VideoBackend* const videoBackend, InputState* const inputState,
                 StateStack<LayerBase>* const layerStack)
        : m_videoBackend(videoBackend), m_inputState(inputState), m_layerStack(layerStack) {}

    template <typename T, typename... Args> std::unique_ptr<LayerBase> create(Args&&... args) {
        LayerDependencies deps = {m_videoBackend, m_inputState, m_layerStack, this};

        return std::make_unique<T>(deps, std::forward<Args>(args)...);
    }

  private:
    VideoBackend* const m_videoBackend;
    InputState* const m_inputState;
    StateStack<LayerBase>* const m_layerStack;
};

} // namespace Core