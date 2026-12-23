#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>

using namespace geode::prelude;

class SayoView : public CCNode {
    CCDrawNode* m_draw = nullptr;
    bool m_down[3] = {false, false, false}; // izquierda, salto, derecha
    float m_flash[3] = {0.f, 0.f, 0.f};     // tiempo minimo encendida
    int m_count[3] = {0, 0, 0};
    int m_total = 0;
    CCLabelBMFont* m_labels[3] = {nullptr, nullptr, nullptr};
    CCLabelBMFont* m_screen = nullptr;

    bool lit(int i) { return m_down[i] || m_flash[i] > 0.f; }

    void update(float dt) override {
        for (int i = 0; i < 3; i++) {
            if (m_flash[i] <= 0.f) continue;
            m_flash[i] -= dt;
            if (m_flash[i] <= 0.f) redraw();
        }
    }

    void box(float x, float y, float w, float h, float fill) {
        CCPoint v[4] = { {x, y}, {x + w, y}, {x + w, y + h}, {x, y + h} };
        m_draw->drawPolygon(v, 4, {1, 1, 1, fill}, 0.5f, {1, 1, 1, 0.9f});
    }

    void circle(float cx, float cy, float r) {
        CCPoint v[24];
        for (int i = 0; i < 24; i++) {
            float a = i * 6.2831853f / 24.f;
            v[i] = {cx + r * std::cos(a), cy + r * std::sin(a)};
        }
        m_draw->drawPolygon(v, 24, {1, 1, 1, 0.f}, 0.5f, {1, 1, 1, 0.9f});
    }

    void redraw() {
        m_draw->clear();
        box(0, 0, 100, 68, 0.f);   // placa
        box(72, 68, 12, 4, 0.f);   // puerto
        box(73, 72, 10, 12, 0.f);  // conector
        box(76, 84, 4, 8, 0.f);    // cable
        for (float x : {4.5f, 95.5f})
            for (float y : {4.5f, 63.5f}) circle(x, y, 2.5f);
        circle(21, 50, 14);        // perilla
        circle(21, 50, 11);
        box(25, 49.7f, 7, 0.6f, 1.f);
        box(48, 46, 40, 18, 0.f);  // pantalla
        for (int i = 0; i < 3; i++) {
            float x = 5 + i * 31.f;
            box(x, 5, 28, 28, lit(i) ? 0.35f : 0.f);
            box(x + 4, 10, 20, 21, lit(i) ? 0.35f : 0.f);
        }
    }

    CCLabelBMFont* label(char const* text, float x, float y, float scale) {
        auto l = CCLabelBMFont::create(text, "chatFont.fnt");
        l->setScale(scale);
        l->setPosition({x, y});
        this->addChild(l);
        return l;
    }

    bool init() override {
        if (!CCNode::init()) return false;
        m_draw = CCDrawNode::create();
        m_draw->setBlendFunc({GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA});
        this->addChild(m_draw);
        for (int i = 0; i < 3; i++) m_labels[i] = label("0", 19.f + i * 31.f, 20.5f, 0.55f);
        m_screen = label("0", 68.f, 55.f, 0.6f);
        label("QwQ", 68.f, 39.f, 0.55f);
        this->scheduleUpdate();
        redraw();
        return true;
    }

public:
    static SayoView* create() {
        auto ret = new SayoView();
        if (ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }

    // PlayerButton: 1 = salto, 2 = izquierda, 3 = derecha
    void press(int button, bool down) {
        int i = button == 1 ? 1 : button == 2 ? 0 : button == 3 ? 2 : -1;
        if (i < 0 || m_down[i] == down) return;
        m_down[i] = down;
        if (down) {
            m_flash[i] = 0.08f;
            m_labels[i]->setString(std::to_string(++m_count[i]).c_str());
            m_screen->setString(std::to_string(++m_total).c_str());
        }
        redraw();
    }
};

class $modify(PlayLayer) {
    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;
        auto mod = Mod::get();
        if (!mod->getSettingValue<bool>("enabled") || !m_uiLayer) return true;

        auto view = SayoView::create();
        auto win = CCDirector::get()->getWinSize();
        float scale = mod->getSettingValue<double>("scale");
        float x = mod->getSettingValue<double>("pos-x") / 100.0;
        float y = mod->getSettingValue<double>("pos-y") / 100.0;
        view->setScale(scale);
        view->setPosition({
            (win.width - 100 * scale) * x,
            (win.height - 92 * scale) * y
        });
        view->setID("sayo-view"_spr);
        m_uiLayer->addChild(view, 100);
        return true;
    }
};

class $modify(GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
        if (!isPlayer1 || !m_uiLayer) return;
        if (auto node = m_uiLayer->getChildByID("sayo-view"_spr)) {
            static_cast<SayoView*>(node)->press(button, down);
        }
    }
};
