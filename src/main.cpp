#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <set>

using namespace geode::prelude;

static constexpr int FILL = 211;  // цветной квадрат, на нём строятся все стили
static constexpr char const* NAMES[] = {"Неон", "Модерн", "Техно", "Полосы",
    "Ачерон", "Кровь", "Лёд", "Руины"};
static constexpr int STYLES = 8;

// HSV поверх белого цвета: тон, насыщенность, яркость
static constexpr char const* RED  = "0a1a0a1a1";
static constexpr char const* GREY = "0a0a-0.6a1a1";
static constexpr char const* DARK = "0a0a-0.8a1a1";
static constexpr char const* ICE  = "190a0.6a0a1a1";

class $modify(DecoUI, EditorUI) {
    bool init(LevelEditorLayer* lel) {
        if (!EditorUI::init(lel)) return false;
        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        auto h = CCDirector::get()->getWinSize().height;
        auto add = [&](char const* text, SEL_MenuHandler fn, float y) {
            auto spr = ButtonSprite::create(text);
            spr->setScale(0.5f);
            auto btn = CCMenuItemSpriteExtra::create(spr, this, fn);
            btn->setPosition({75.f, y});
            menu->addChild(btn);
        };
        add("Deco", menu_selector(DecoUI::onDeco), h / 2 + 20);
        add("Style", menu_selector(DecoUI::onStyle), h / 2 - 10);
        this->addChild(menu, 100);
        return true;
    }

    void onStyle(CCObject*) {
        int s = (Mod::get()->getSavedValue<int>("style", 0) + 1) % STYLES;
        Mod::get()->setSavedValue<int>("style", s);
        Notification::create(fmt::format("Стиль: {}", NAMES[s]))->show();
    }

    // квадрат: центр (x, y), размеры w и h в единицах редактора (блок = 30)
    void part(std::string& out, float x, float y, float w, float h,
              int color, float rot = 0, int order = 1,
              char const* hsv = nullptr) {
        out += fmt::format("1,{},2,{},3,{},6,{},128,{},129,{},21,{},24,5,25,{},121,1",
            FILL, x, y - 90.f, rot, w / 30.f, h / 30.f, color, order);
        if (hsv) out += fmt::format(",41,1,43,{}", hsv);
        out += ";";
    }

    void onDeco(CCObject*) {
        std::vector<CCPoint> blocks;
        std::set<std::pair<int, int>> grid;
        auto key = [](CCPoint p) {
            return std::make_pair((int)std::lround(p.x), (int)std::lround(p.y));
        };
        for (auto obj : CCArrayExt<GameObject*>(this->getSelectedObjects())) {
            if (obj->m_objectType != GameObjectType::Solid) continue;
            blocks.push_back(obj->getPosition());
            grid.insert(key(obj->getPosition()));
        }
        if (blocks.empty()) {
            Notification::create("Сначала выдели блоки")->show();
            return;
        }
        if (blocks.size() > 500) {
            Notification::create("Не больше 500 блоков за раз")->show();
            return;
        }

        int style = Mod::get()->getSavedValue<int>("style", 0);
        std::string out;
        for (auto p : blocks) {
            float x = p.x, y = p.y;
            // край рисуется только там, где нет соседнего выделенного блока
            auto edges = [&](float t, float inset, int color,
                             char const* hsv = nullptr) {
                auto free = [&](float dx, float dy) {
                    return !grid.count(key({x + dx, y + dy}));
                };
                float o = 15.f - inset - t / 2;
                if (free(0, 30))  part(out, x, y + o, 30, t, color, 0, 3, hsv);
                if (free(0, -30)) part(out, x, y - o, 30, t, color, 0, 3, hsv);
                if (free(-30, 0)) part(out, x - o, y, t, 30, color, 0, 3, hsv);
                if (free(30, 0))  part(out, x + o, y, t, 30, color, 0, 3, hsv);
            };
            switch (style) {
                case 0: // Неон: чёрная заливка, край цвета P1
                    part(out, x, y, 30, 30, 1010);
                    edges(2, 0, 1005);
                    break;
                case 1: // Модерн: двойная белая рамка
                    part(out, x, y, 30, 30, 1010);
                    edges(2, 0, 1011);
                    edges(1, 5, 1011);
                    break;
                case 2: // Техно: ромб в центре
                    part(out, x, y, 30, 30, 1010);
                    part(out, x, y, 10, 10, 1006, 45, 2);
                    part(out, x, y, 4, 4, 1011, 45, 3);
                    edges(1.5f, 0, 1006);
                    break;
                case 3: // Полосы: диагонали
                    part(out, x, y, 30, 30, 1010);
                    for (float d : {-8.f, 0.f, 8.f})
                        part(out, x + d, y, 2.5f, 20, 1005, 45, 2);
                    edges(2, 0, 1011);
                    break;
                case 4: { // Ачерон: чёрно-серый с красными трещинами
                    part(out, x, y, 30, 30, 1010);
                    int v = std::abs((int)(x / 30) * 7 + (int)(y / 30) * 13) % 3;
                    if (v == 0) {
                        part(out, x - 3, y + 3, 1.5f, 16, 1011, 35, 2, RED);
                        part(out, x + 3, y - 5, 1.5f, 10, 1011, -40, 2, RED);
                    } else if (v == 1) {
                        part(out, x, y, 8, 8, 1011, 45, 2, DARK);
                        part(out, x, y, 3, 3, 1011, 45, 3, RED);
                    }
                    edges(2.5f, 0, 1011, GREY);
                    edges(1, 4, 1011, DARK);
                    break;
                }
                case 5: // Кровь: красный контур и ромб
                    part(out, x, y, 30, 30, 1010);
                    part(out, x, y, 12, 12, 1011, 45, 2, RED);
                    part(out, x, y, 8, 8, 1010, 45, 3);
                    edges(2, 0, 1011, RED);
                    break;
                case 6: // Лёд: голубые блики
                    part(out, x, y, 30, 30, 1010);
                    part(out, x - 4, y + 2, 2, 18, 1011, 45, 2, ICE);
                    part(out, x + 5, y - 4, 1, 10, 1011, 45, 2);
                    edges(2, 0, 1011, ICE);
                    edges(0.7f, 4, 1011);
                    break;
                default: // Руины: серая кладка
                    part(out, x, y, 30, 30, 1011, 0, 1, DARK);
                    part(out, x, y, 30, 1.5f, 1010, 0, 2);
                    part(out, x - 7, y + 7.5f, 1.5f, 15, 1010, 0, 2);
                    part(out, x + 7, y - 7.5f, 1.5f, 15, 1010, 0, 2);
                    edges(2, 0, 1011, GREY);
            }
        }
        // одна вставка = одна отмена
        this->pasteObjects(out, true, false);
        this->updateButtons();
    }
};
