/*
**	Fire & Manoeuvre
**
**	This program is free software: you can redistribute it and/or modify
**	it under the terms of the GNU General Public License as published by
**	the Free Software Foundation, either version 3 of the License, or
**	(at your option) any later version.
**
**	This program is distributed in the hope that it will be useful,
**	but WITHOUT ANY WARRANTY; without even the implied warranty of
**	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**	GNU General Public License for more details.
**
**	You should have received a copy of the GNU General Public License
**	along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/
// FILE: W3DDebugMenu.cpp /////////////////////////////////////////////////////////
// Fire & Manoeuvre: the END-key debug menu (see header).
/////////////////////////////////////////////////////////////////////////////////

#include "W3DDevice/GameClient/W3DDebugMenu.h"
#include "W3DDevice/GameClient/W3DModelStudy.h"

#include "Common/GlobalData.h"
#include "Common/MessageStream.h"
#include "Common/Money.h"
#include "Common/Player.h"
#include "Common/PlayerList.h"
#include "Common/Science.h"
#include "GameClient/Color.h"
#include "GameClient/Display.h"
#include "GameClient/DisplayString.h"
#include "GameClient/DisplayStringManager.h"
#include "GameClient/Drawable.h"
#include "GameClient/GameFont.h"
#include "GameClient/InGameUI.h"
#include "GameClient/KeyDefs.h"
#include "GameClient/View.h"
#include "GameLogic/Damage.h"
#include "GameLogic/GameLogic.h"
#include "GameLogic/Module/BodyModule.h"
#include "GameLogic/Object.h"
#include "GameLogic/PartitionManager.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <string>
#include <vector>


namespace FamDebug
{
namespace
{
Flags s_flags;
bool s_captureArmed = false;
bool s_open = false;
int s_cursor = 1;
int s_hover = -1;

enum Id
{
	H_DISPLAY, TIME_OF_DAY, WEATHER, GRAPHICS, FPS, LIGHTS, FIRE_LOG, CAPTURE, STUDY,
	H_GAME, CASH, INSTANT_BUILD, REVEAL, POWERS, SCIENCES, DAMAGE, DESTROY,
	ROW_COUNT
};
enum Kind { HEADER, CHOICE, ACTION };
struct Row
{
	Id id;
	Kind kind;
	const char *label;
	std::vector<const char *> choices;
};
const std::vector<Row> &rows()
{
	static const std::vector<Row> r = {
		{ H_DISPLAY, HEADER, "Display (this computer only)", {} },
		{ TIME_OF_DAY, CHOICE, "Time of day", { "Auto", "Dawn", "Day", "Dusk", "Night", "Fast cycle (2 min)" } },
		{ WEATHER, CHOICE, "Weather", { "Auto", "Clear", "Cloudy", "Overcast", "Rain", "Storm" } },
		{ GRAPHICS, CHOICE, "Fire & Manoeuvre graphics", { "On", "Off (original look)" } },
		{ FPS, CHOICE, "Frame rate", { "Hidden", "Shown" } },
		{ LIGHTS, CHOICE, "Light markers", { "Hidden", "Shown" } },
		{ FIRE_LOG, CHOICE, "Fire light log", { "Off", "On" } },
		{ CAPTURE, ACTION, "Save this frame (before and after effects)", {} },
		{ STUDY, ACTION, "Photograph all models", {} },
		{ H_GAME, HEADER, "Game (skirmish and single player only)", {} },
		{ CASH, ACTION, "Add $10,000", {} },
		{ INSTANT_BUILD, CHOICE, "Instant build", { "Off", "On" } },
		{ REVEAL, ACTION, "Reveal the map", {} },
		{ POWERS, CHOICE, "Special powers always ready", { "Off", "On" } },
		{ SCIENCES, ACTION, "Give all general's powers", {} },
		{ DAMAGE, ACTION, "Damage selected units by half", {} },
		{ DESTROY, ACTION, "Destroy selected units", {} },
	};
	return r;
}

bool gameRow(Id id) { return id > H_GAME; }

void giveAllSciences(Player *player)
{
	if (!TheScienceStore)
		return;
	const std::vector<AsciiString> names = TheScienceStore->friend_getScienceNames();
	for (const AsciiString &n : names)
	{
		const ScienceType st = TheScienceStore->getScienceFromInternalName(n);
		if (st != SCIENCE_INVALID && TheScienceStore->isScienceGrantable(st))
			player->grantScience(st);
	}
}

Player *localPlayer()
{
	return ThePlayerList ? ThePlayerList->getLocalPlayer() : nullptr;
}

bool gameAvailable()
{
	return TheGameLogic && TheGameLogic->isInGame() && !TheGameLogic->isInShellGame() &&
		!TheGameLogic->isInMultiplayerGame() && !TheGameLogic->isLoadingMap() && localPlayer() != nullptr;
}

void say(const char *text)
{
	if (TheInGameUI && TheGameLogic && TheGameLogic->isInGame() && !TheGameLogic->isInShellGame())
	{
		UnicodeString u;
		u.translate(AsciiString(text));
		TheInGameUI->messageNoFormat(u);
	}
}

int value(Id id)
{
	switch (id)
	{
	case TIME_OF_DAY: return s_flags.timeOfDay;
	case WEATHER: return s_flags.weather;
	case GRAPHICS: return s_flags.graphicsOff ? 1 : 0;
	case FPS: return s_flags.showFps ? 1 : 0;
	case LIGHTS: return s_flags.showLights ? 1 : 0;
	case FIRE_LOG: return s_flags.fireLog ? 1 : 0;
	case INSTANT_BUILD: { Player *p = localPlayer(); return (p && p->buildsInstantly()) ? 1 : 0; }
	case POWERS: return (TheGlobalData && !TheGlobalData->m_specialPowerUsesDelay) ? 1 : 0;
	default: return 0;
	}
}

void forEachSelected(void (*fn)(Object *))
{
	if (!TheInGameUI)
		return;
	const DrawableList *list = TheInGameUI->getAllSelectedDrawables();
	if (!list)
		return;
	std::vector<ObjectID> ids;
	for (Drawable *d : *list)
		if (d && d->getObject())
			ids.push_back(d->getObject()->getID());
	for (ObjectID id : ids)
		if (Object *o = TheGameLogic->findObjectByID(id))
			fn(o);
}

void setValue(Id id, int v)
{
	const Row *row = nullptr;
	for (const Row &r : rows())
		if (r.id == id)
			row = &r;
	if (!row || row->kind != CHOICE)
		return;
	const int n = static_cast<int>(row->choices.size());
	v = ((v % n) + n) % n;
	if (gameRow(id) && !gameAvailable())
		return;
	switch (id)
	{
	case TIME_OF_DAY: s_flags.timeOfDay = v; break;
	case WEATHER: s_flags.weather = v; break;
	case GRAPHICS:
		s_flags.graphicsOff = (v == 1);
		if (TheWritableGlobalData)
			TheWritableGlobalData->m_originalLook = s_flags.graphicsOff;
		break;
	case FPS: s_flags.showFps = (v == 1); break;
	case LIGHTS: s_flags.showLights = (v == 1); break;
	case FIRE_LOG: s_flags.fireLog = (v == 1); break;
	case INSTANT_BUILD:
		if (Player *p = localPlayer())
			if ((p->buildsInstantly() ? 1 : 0) != v)
			{
				p->toggleInstantBuild();
				say(v ? "Debug: instant build on" : "Debug: instant build off");
			}
		break;
	case POWERS:
		if (TheWritableGlobalData)
		{
			TheWritableGlobalData->m_specialPowerUsesDelay = (v == 1) ? FALSE : TRUE;
			say(v ? "Debug: special powers always ready" : "Debug: special powers recharge normally");
		}
		break;
	default: break;
	}
}

void act(Id id)
{
	if (gameRow(id) && !gameAvailable())
		return;
	switch (id)
	{
	case CAPTURE:
		s_captureArmed = true;
		break;
	case STUDY:
		FamStudy::toggle();
		break;
	case CASH:
		if (Player *p = localPlayer())
		{
			p->getMoney()->deposit(10000);
			say("Debug: added $10,000");
		}
		break;
	case REVEAL:
		if (Player *p = localPlayer())
			if (ThePartitionManager)
			{
				ThePartitionManager->revealMapForPlayerPermanently(p->getPlayerIndex());
				say("Debug: map revealed");
			}
		break;
	case SCIENCES:
		if (Player *p = localPlayer())
		{
			giveAllSciences(p);
			say("Debug: all general's powers given");
		}
		break;
	case DAMAGE:
		forEachSelected([](Object *o) {
			if (o->isEffectivelyDead() || !o->getBodyModule())
				return;
			DamageInfo info;
			info.in.m_damageType = DAMAGE_UNRESISTABLE;
			info.in.m_deathType = DEATH_NORMAL;
			info.in.m_sourceID = INVALID_ID;
			info.in.m_amount = o->getBodyModule()->getMaxHealth() * 0.5f;
			o->attemptDamage(&info);
		});
		break;
	case DESTROY:
		forEachSelected([](Object *o) {
			if (!o->isEffectivelyDead())
				o->kill();
		});
		break;
	default: break;
	}
}

// Activate a row: actions run, choices step on (or back).
void activate(int index, int step)
{
	const std::vector<Row> &r = rows();
	if (index < 0 || index >= static_cast<int>(r.size()))
		return;
	const Row &row = r[index];
	if (row.kind == ACTION)
		act(row.id);
	else if (row.kind == CHOICE)
		setValue(row.id, value(row.id) + step);
}

void moveCursor(int dir)
{
	const int n = static_cast<int>(rows().size());
	int i = s_cursor;
	for (int k = 0; k < n; ++k)
	{
		i = ((i + dir) % n + n) % n;
		if (rows()[i].kind != HEADER)
		{
			s_cursor = i;
			return;
		}
	}
}

// Layout (screen pixels), set when drawn.
struct Layout
{
	int x = 0, y = 0, w = 0, h = 0, rowsTop = 0, rowH = 1;
} s_layout;

int rowAt(int mx, int my)
{
	const Layout &L = s_layout;
	if (mx < L.x || mx >= L.x + L.w || my < L.rowsTop)
		return -1;
	const int i = (my - L.rowsTop) / std::max(L.rowH, 1);
	return (i >= 0 && i < static_cast<int>(rows().size())) ? i : -1;
}

bool insidePanel(int mx, int my)
{
	const Layout &L = s_layout;
	return s_open && mx >= L.x && mx < L.x + L.w && my >= L.y && my < L.y + L.h;
}

#if defined(__APPLE__)
// On a Mac the Option key opens it too, as a tap on its own: pressed and let go quickly, with
// no other key or click between. Option stays Alt to the game (held for its commands, or with
// other keys), and its messages are always passed on.
bool s_optionArmed = false;
std::chrono::steady_clock::time_point s_optionDown;
#endif

class Translator : public GameMessageTranslator
{
public:
	virtual GameMessageDisposition translateGameMessage(const GameMessage *msg) override
	{
		const GameMessage::Type t = msg->getType();
		if (t == GameMessage::MSG_RAW_KEY_DOWN || t == GameMessage::MSG_RAW_KEY_UP)
		{
			const int key = msg->getArgument(0)->integer;
			const int state = msg->getArgument(1)->integer;
			const bool down = (t == GameMessage::MSG_RAW_KEY_DOWN) && (state & KEY_STATE_DOWN);
#if defined(__APPLE__)
			if (key == KEY_LALT || key == KEY_RALT)
			{
				if (t == GameMessage::MSG_RAW_KEY_DOWN)
				{
					if (!(state & KEY_STATE_AUTOREPEAT))
					{
						s_optionArmed = true;
						s_optionDown = std::chrono::steady_clock::now();
					}
				}
				else if (s_optionArmed)
				{
					s_optionArmed = false;
					if (std::chrono::steady_clock::now() - s_optionDown < std::chrono::milliseconds(400))
						s_open = !s_open;
				}
				return KEEP_MESSAGE;
			}
			if (t == GameMessage::MSG_RAW_KEY_DOWN)
				s_optionArmed = false;
#endif
			if (key == KEY_END)
			{
				if (down && !(state & KEY_STATE_AUTOREPEAT))
					s_open = !s_open;
				return DESTROY_MESSAGE;
			}
			if (!s_open)
				return KEEP_MESSAGE;
			switch (key)
			{
			case KEY_UP: if (down) moveCursor(-1); return DESTROY_MESSAGE;
			case KEY_DOWN: if (down) moveCursor(1); return DESTROY_MESSAGE;
			case KEY_LEFT: if (down) activate(s_cursor, -1); return DESTROY_MESSAGE;
			case KEY_RIGHT: if (down) activate(s_cursor, 1); return DESTROY_MESSAGE;
			case KEY_ENTER:
			case KEY_KPENTER:
			case KEY_SPACE:
				if (down && !(state & KEY_STATE_AUTOREPEAT))
					activate(s_cursor, 1);
				return DESTROY_MESSAGE;
			case KEY_ESC:
				if (down)
					s_open = false;
				return DESTROY_MESSAGE;
			default:
				return KEEP_MESSAGE;
			}
		}
#if defined(__APPLE__)
		if (t == GameMessage::MSG_RAW_MOUSE_LEFT_BUTTON_DOWN || t == GameMessage::MSG_RAW_MOUSE_RIGHT_BUTTON_DOWN ||
			t == GameMessage::MSG_RAW_MOUSE_MIDDLE_BUTTON_DOWN || t == GameMessage::MSG_RAW_MOUSE_LEFT_DOUBLE_CLICK ||
			t == GameMessage::MSG_RAW_MOUSE_RIGHT_DOUBLE_CLICK || t == GameMessage::MSG_RAW_MOUSE_WHEEL)
			s_optionArmed = false;
#endif
		if (!s_open)
			return KEEP_MESSAGE;
		switch (t)
		{
		case GameMessage::MSG_RAW_MOUSE_POSITION:
		{
			const ICoord2D p = msg->getArgument(0)->pixel;
			s_hover = rowAt(p.x, p.y);
			return KEEP_MESSAGE;
		}
		case GameMessage::MSG_RAW_MOUSE_LEFT_BUTTON_DOWN:
		case GameMessage::MSG_RAW_MOUSE_LEFT_DOUBLE_CLICK:
		case GameMessage::MSG_RAW_MOUSE_RIGHT_BUTTON_DOWN:
		case GameMessage::MSG_RAW_MOUSE_RIGHT_DOUBLE_CLICK:
		{
			const ICoord2D p = msg->getArgument(0)->pixel;
			if (!insidePanel(p.x, p.y))
				return KEEP_MESSAGE;
			const int i = rowAt(p.x, p.y);
			if (i >= 0 && rows()[i].kind != HEADER)
			{
				s_cursor = i;
				const bool right = t == GameMessage::MSG_RAW_MOUSE_RIGHT_BUTTON_DOWN || t == GameMessage::MSG_RAW_MOUSE_RIGHT_DOUBLE_CLICK;
				activate(i, right ? -1 : 1);
			}
			return DESTROY_MESSAGE;
		}
		case GameMessage::MSG_RAW_MOUSE_LEFT_BUTTON_UP:
		case GameMessage::MSG_RAW_MOUSE_RIGHT_BUTTON_UP:
		case GameMessage::MSG_RAW_MOUSE_LEFT_DRAG:
		case GameMessage::MSG_RAW_MOUSE_RIGHT_DRAG:
		{
			const ICoord2D p = msg->getArgument(0)->pixel;
			return insidePanel(p.x, p.y) ? DESTROY_MESSAGE : KEEP_MESSAGE;
		}
		default:
			return KEEP_MESSAGE;
		}
	}
};

MessageStream *s_attachedTo = nullptr;

// Text drawing: a small pool of display strings, re-set only when their text changes.
struct Text
{
	DisplayString *ds = nullptr;
	std::string text;
	GameFont *font = nullptr;
};
std::vector<Text> s_texts;
size_t s_textUsed = 0;
GameFont *s_font = nullptr;
GameFont *s_small = nullptr;
int s_fontPx = 0;

void text(int x, int y, const std::string &str, Color c, GameFont *font)
{
	if (!TheDisplayStringManager || !font)
		return;
	if (s_textUsed >= s_texts.size())
		s_texts.emplace_back();
	Text &t = s_texts[s_textUsed++];
	if (!t.ds)
		t.ds = TheDisplayStringManager->newDisplayString();
	if (!t.ds)
		return;
	if (t.font != font)
	{
		t.ds->setFont(font);
		t.font = font;
	}
	if (t.text != str)
	{
		UnicodeString u;
		u.translate(AsciiString(str.c_str()));
		t.ds->setText(u);
		t.text = str;
	}
	t.ds->draw(x, y, c, GameMakeColor(0, 0, 0, 255));
}

// Light markers.
struct Marker
{
	float x, y, z, r, g, b, outer, ratio;
	char kind;
};
std::vector<Marker> s_markers;

// Frame rate.
std::chrono::steady_clock::time_point s_lastFrame;
bool s_haveFrame = false;
float s_frameMs = 16.7f;
}

const Flags &flags()
{
	return s_flags;
}

bool takeFrameCapture()
{
	const bool armed = s_captureArmed;
	s_captureArmed = false;
	return armed;
}

void report(const char *text)
{
	say(text);
}

void beginLights()
{
	s_markers.clear();
}

void noteLight(float x, float y, float z, float r, float g, float b, float outer, char kind, float ratio)
{
	if (s_flags.showLights && s_markers.size() < 64u)
		s_markers.push_back(Marker{ x, y, z, r, g, b, outer, ratio, kind });
}

void draw()
{
	if (TheMessageStream && s_attachedTo != TheMessageStream)
	{
		TheMessageStream->attachTranslator(new Translator, 5);
		s_attachedTo = TheMessageStream;
	}
	const auto now = std::chrono::steady_clock::now();
	if (s_haveFrame)
	{
		const float ms = std::chrono::duration<float, std::milli>(now - s_lastFrame).count();
		s_frameMs += (std::clamp(ms, 0.0f, 500.0f) - s_frameMs) * 0.08f;
	}
	s_lastFrame = now;
	s_haveFrame = true;
	// The cheat switches never outlive a single player game: a network game (or the menus)
	// always starts with special powers recharging as normal.
	if (!gameAvailable() && TheGlobalData && TheWritableGlobalData && !TheGlobalData->m_specialPowerUsesDelay)
		TheWritableGlobalData->m_specialPowerUsesDelay = TRUE;
	s_textUsed = 0;
	if (!TheDisplay || !TheFontLibrary || (!s_open && !s_flags.showFps && !s_flags.showLights))
		return;

	const int W = static_cast<int>(TheDisplay->getWidth());
	const int H = static_cast<int>(TheDisplay->getHeight());
	const float scale = std::clamp(static_cast<float>(H) / 1080.0f, 0.8f, 2.2f);
	const int px = static_cast<int>(13.0f * scale + 0.5f);
	if (px != s_fontPx)
	{
		s_fontPx = px;
		s_font = TheFontLibrary->getFont("Arial", px, FALSE);
		s_small = TheFontLibrary->getFont("Arial", std::max(9, px - 3), FALSE);
	}
	const Color white = GameMakeColor(235, 238, 242, 255);
	const Color grey = GameMakeColor(130, 135, 142, 255);
	const Color amber = GameMakeColor(255, 196, 92, 255);
	const Color blue = GameMakeColor(140, 200, 255, 255);

	if (s_flags.showLights && TheTacticalView)
	{
		for (const Marker &m : s_markers)
		{
			Coord3D w = { m.x, m.y, m.z };
			ICoord2D sp;
			if (!TheTacticalView->worldToScreen(&w, &sp))
				continue;
			const float mx = std::max(m.r, std::max(m.g, std::max(m.b, 1e-3f)));
			const Color c = GameMakeColor(static_cast<UnsignedByte>(255.0f * m.r / mx), static_cast<UnsignedByte>(255.0f * m.g / mx),
				static_cast<UnsignedByte>(255.0f * m.b / mx), 255);
			const int s = static_cast<int>(5.0f * scale);
			TheDisplay->drawFillRect(sp.x - s - 1, sp.y - s - 1, 2 * s + 2, 2 * s + 2, GameMakeColor(0, 0, 0, 200));
			TheDisplay->drawFillRect(sp.x - s, sp.y - s, 2 * s, 2 * s, c);
			char buf[64];
			std::snprintf(buf, sizeof(buf), "%c %.1fx r%.0f", m.kind, m.ratio, m.outer);
			text(sp.x + s + 3, sp.y - s, buf, white, s_small);
		}
	}

	if (s_flags.showFps)
	{
		char buf[96];
		std::snprintf(buf, sizeof(buf), "%.0f fps  %.1f ms", 1000.0f / std::max(s_frameMs, 0.1f), s_frameMs);
		const int bw = static_cast<int>(150 * scale), bh = static_cast<int>(22 * scale);
		TheDisplay->drawFillRect(W / 2 - bw / 2, static_cast<int>(6 * scale), bw, bh, GameMakeColor(10, 12, 16, 200));
		text(W / 2 - bw / 2 + static_cast<int>(10 * scale), static_cast<int>(9 * scale), buf, white, s_font);
	}

	if (!s_open)
		return;

	const std::vector<Row> &r = rows();
	Layout &L = s_layout;
	L.rowH = static_cast<int>(px * 1.75f);
	L.w = static_cast<int>(470 * scale);
	L.x = static_cast<int>(24 * scale);
	L.y = static_cast<int>(90 * scale);
	const int titleH = static_cast<int>(px * 2.2f);
	const int footH = static_cast<int>(px * 3.6f);
	L.rowsTop = L.y + titleH;
	L.h = titleH + L.rowH * static_cast<int>(r.size()) + footH;
	const int pad = static_cast<int>(12 * scale);
	TheDisplay->drawFillRect(L.x, L.y, L.w, L.h, GameMakeColor(10, 12, 16, 222));
	TheDisplay->drawOpenRect(L.x, L.y, L.w, L.h, 1.0f, GameMakeColor(90, 110, 140, 255));
	text(L.x + pad, L.y + static_cast<int>(px * 0.6f), "DEBUG MENU", amber, s_font);

	const bool game = gameAvailable();
	for (size_t i = 0; i < r.size(); ++i)
	{
		const Row &row = r[i];
		const int y = L.rowsTop + static_cast<int>(i) * L.rowH;
		const int ty = y + (L.rowH - px) / 2 - 1;
		if (row.kind == HEADER)
		{
			text(L.x + pad, ty, row.label, blue, s_small);
			continue;
		}
		const bool enabled = !gameRow(row.id) || game;
		if (static_cast<int>(i) == s_cursor)
			TheDisplay->drawFillRect(L.x + 2, y, L.w - 4, L.rowH, GameMakeColor(48, 78, 122, 230));
		else if (static_cast<int>(i) == s_hover)
			TheDisplay->drawFillRect(L.x + 2, y, L.w - 4, L.rowH, GameMakeColor(36, 46, 62, 220));
		text(L.x + pad * 2, ty, row.label, enabled ? white : grey, s_font);
		if (row.id == STUDY)
			text(L.x + static_cast<int>(L.w * 0.56f), ty, FamStudy::statusText(), amber, s_font);
		if (row.kind == CHOICE)
		{
			const int v = value(row.id);
			std::string choice = std::string("< ") + row.choices[std::clamp(v, 0, static_cast<int>(row.choices.size()) - 1)] + " >";
			text(L.x + static_cast<int>(L.w * 0.56f), ty, choice, enabled ? amber : grey, s_font);
		}
	}
	const int fy = L.rowsTop + L.rowH * static_cast<int>(r.size()) + static_cast<int>(px * 0.4f);
	text(L.x + pad, fy, "Up/Down choose   Left/Right or click change   Enter do", grey, s_small);
	text(L.x + pad, fy + static_cast<int>(px * 1.4f),
#if defined(__APPLE__)
		game ? "END, Option or Esc closes" : "Game items: skirmish or single player only. END, Option or Esc closes",
#else
		game ? "END or Esc closes" : "Game items: skirmish or single player only. END or Esc closes",
#endif
		grey, s_small);
}

}
