#pragma once

class App;

class AppWindow
{
protected:
    App& m_app;
    bool m_open = false;
    bool m_focused = false;

public:
    AppWindow(App& app) : m_app{ app } {};
    virtual ~AppWindow() {};

    void open() { m_open = true; }
    void close() { m_open = false; }
    bool is_open() { return m_open; }
    bool is_focused() { return m_focused; }

    // function to wrap ImGui draw calls - child classes must overwrite this
    virtual void draw() = 0;
};
