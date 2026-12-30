/**
 * @file in_esp32.c
 * @brief EN: Turns the buttons and the web pad into keys from the default default.cfg.
 *        PL: Zamienia przyciski i pad WWW na klawisze z domyślnego default.cfg.
 */

#include "quakedef.h"

#include "board.h"

/** EN: Bit of button n in the mask.
 *  PL: Bit przycisku n w masce. */
#define BIT(n)		(1u << (n))

/** EN: What a button does.
 *  PL: Co robi przycisk. */
typedef struct
{
	/** EN: Key sent in the game.
	 *  PL: Klawisz wysyłany w grze. */
	int		game;
	/** EN: Key sent in the menu and console, 0 = nothing.
	 *  PL: Klawisz wysyłany w menu i konsoli, 0 = nic. */
	int		menu;
	/** EN: Used in the game instead of a key: a command that has no key in default.cfg.
	 *  PL: W grze zamiast klawisza: komenda, która nie ma klawisza w default.cfg. */
	char	*command;
} buttonmap_t;

/** EN: Action of each button. The comment on the right gives the command from default.cfg.
 *  PL: Działanie każdego przycisku. Komentarz z prawej podaje komendę z default.cfg. */
static const buttonmap_t buttonmap[BTN_COUNT] =
{
	[BTN_UP]			= {K_UPARROW,		K_UPARROW},
	[BTN_DOWN]			= {K_DOWNARROW,		K_DOWNARROW},
	[BTN_LEFT]			= {K_LEFTARROW,		K_LEFTARROW},
	[BTN_RIGHT]			= {K_RIGHTARROW,	K_RIGHTARROW},
	[BTN_FIRE]			= {K_CTRL,			K_ENTER},		// +attack
	[BTN_USE]			= {K_TAB,			K_ESCAPE},		// +showscores
	[BTN_JUMP]			= {K_SPACE,			'y'},			// +jump, EN: "yes" in questions PL: w pytaniach "tak"
	[BTN_STRAFE]		= {K_ALT,			0},				// +strafe
	[BTN_WEAPON]		= {'/',				K_BACKSPACE},	// impulse 10
	[BTN_STRAFE_R]		= {'.',				K_RIGHTARROW},	// +moveright
	[BTN_STRAFE_L]		= {',',				K_LEFTARROW},	// +moveleft
	[BTN_MENU]			= {K_ESCAPE,		K_ESCAPE},
	[BTN_SWIM_DOWN]		= {'c',				0},				// +movedown
	[BTN_PREV_WEAPON]	= {0,				0,	"impulse 12\n"},
	[BTN_LOOK_UP]		= {K_PGDN,			0},				// +lookup
	[BTN_LOOK_DOWN]		= {K_DEL,			0},				// +lookdown
};

/** EN: Buttons from the last reading.
 *  PL: Przyciski z ostatniego odczytu. */
static unsigned	pressed;
/** EN: Key sent when each button was pressed, 0 = none.
 *  PL: Klawisz wysłany przy wciśnięciu każdego przycisku, 0 = żaden. */
static int		heldkey[BTN_COUNT];
/** EN: Turning with the stick on the page, from -100 (left) to 100 (right).
 *  PL: Obrót gałką na stronie, od -100 (w lewo) do 100 (w prawo). */
static int		stickturn;

/**
 * @brief EN: Reads the buttons and passes their changes to the engine as keys. Called by the engine in
 *            every frame.
 *        PL: Odczytuje przyciski i przekazuje silnikowi ich zmiany jako klawisze. Silnik woła ją w każdej
 *            klatce.
 */
void Sys_SendKeyEvents (void)
{
	static int64_t	last;		// EN: time of the previous call, us PL: czas poprzedniego wywołania, us
	int64_t			now;
	unsigned		mask, change;
	int				i, key, speed;

	now = board_time_us ();

	// EN: SCR_ModalMessage() waits for a key in a tight loop, so let other tasks run then.
	// PL: SCR_ModalMessage() czeka na klawisz w ciasnej pętli, więc wtedy oddajemy procesor.
	if (now - last < 1000)
		board_delay_ms (1);
	last = now;

	mask = board_buttons ();

	// EN: With the stick the LEFT and RIGHT bits serve only in the menu and for side steps, IN_Move() does
	//     the turning.
	// PL: Przy gałce bity LEWO i PRAWO służą tylko w menu i do kroku w bok, obrót robi IN_Move().
	stickturn = 0;
	if (board_turn (&speed) && key_dest == key_game && !cls.demoplayback && !(mask & BIT(BTN_STRAFE)))
	{
		stickturn = speed;
		mask &= ~(BIT(BTN_LEFT) | BIT(BTN_RIGHT));
	}

	change = mask ^ pressed;
	pressed = mask;

	for (i=0 ; i<BTN_COUNT ; i++)
	{
		// EN: STRAFE on the page stays on after a touch. If it was turned on in the menu, the key is sent only
		//     after the return to the game.
		// PL: STRAFE na stronie zostaje włączony po dotknięciu. Jeśli włączono go w menu, klawisz wysyłamy
		//     dopiero po powrocie do gry.
		if (!(change & BIT(i)) &&
			!(i == BTN_STRAFE && (mask & BIT(i)) && !heldkey[i] && key_dest == key_game))
			continue;

		if (mask & BIT(i))
		{
			if (key_dest == key_game && buttonmap[i].command)
			{
				if (!cls.demoplayback)
					Cbuf_AddText (buttonmap[i].command);
				continue;
			}
			key = (key_dest == key_game) ? buttonmap[i].game : buttonmap[i].menu;
			heldkey[i] = key;
			if (key)
				Key_Event (key, true);
		}
		else if (heldkey[i])
		{
			// EN: Release the same key, even if a menu has been opened in the meantime.
			// PL: Puszczamy ten sam klawisz, nawet jeśli w międzyczasie otwarto menu.
			key = heldkey[i];
			heldkey[i] = 0;
			Key_Event (key, false);
		}
	}
}

// EN: Required by the engine, nothing to do on this device.
// PL: Wymagana przez silnik, na tym urządzeniu nie ma nic do zrobienia.
void IN_Init (void)
{
}

void IN_Shutdown (void)
{
}

void IN_Commands (void)
{
}

/**
 * @brief EN: Smooth turning with the stick. A full tilt turns as fast as the keys.
 *        PL: Płynny obrót gałką. Pełne wychylenie obraca tak szybko jak klawisze.
 *
 * @param cmd EN: Movement command of the engine, not used.
 *            PL: Komenda ruchu silnika, nieużywana.
 */
void IN_Move (usercmd_t *cmd)
{
	if (stickturn && key_dest == key_game && !cl.paused)
		cl.viewangles[YAW] = anglemod (cl.viewangles[YAW] - cl_yawspeed.value * host_frametime * stickturn / 100);
}
