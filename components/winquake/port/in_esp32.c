// in_esp32.c -- przyciski i pad WWW zamieniane na klawisze z domyslnego default.cfg

#include "quakedef.h"

#include "board.h"

#define BIT(n)		(1u << (n))

typedef struct
{
	int		game;		// klawisz w grze
	int		menu;		// klawisz w menu i konsoli, 0 = nic
	char	*command;	// zamiast klawisza w grze: komenda bez klawisza w default.cfg
} buttonmap_t;

static const buttonmap_t buttonmap[BTN_COUNT] =
{
	[BTN_UP]			= {K_UPARROW,		K_UPARROW},
	[BTN_DOWN]			= {K_DOWNARROW,		K_DOWNARROW},
	[BTN_LEFT]			= {K_LEFTARROW,		K_LEFTARROW},
	[BTN_RIGHT]			= {K_RIGHTARROW,	K_RIGHTARROW},
	[BTN_FIRE]			= {K_CTRL,			K_ENTER},		// +attack
	[BTN_USE]			= {K_TAB,			K_ESCAPE},		// +showscores
	[BTN_JUMP]			= {K_SPACE,			'y'},			// +jump, w pytaniach "tak"
	[BTN_STRAFE]		= {K_ALT,			0},				// +strafe
	[BTN_WEAPON]		= {'/',				K_BACKSPACE},	// impulse 10
	[BTN_STRAFE_R]		= {'.',				K_RIGHTARROW},	// +moveright
	[BTN_STRAFE_L]		= {',',				K_LEFTARROW},	// +moveleft
	[BTN_MENU]			= {K_ESCAPE,		K_ESCAPE},
	[BTN_SWIM_DOWN]		= {'c',				0},				// +movedown
	[BTN_PREV_WEAPON]	= {0,				0,	"impulse 12\n"},
	[BTN_LOOK_UP]		= {K_PGDN,			0},				// +lookup, tak jest w default.cfg
	[BTN_LOOK_DOWN]		= {K_DEL,			0},				// +lookdown
};

static unsigned	pressed;				// przyciski z ostatniego odczytu
static int		heldkey[BTN_COUNT];		// klawisz wyslany przy wcisnieciu, 0 = zaden
static int		stickturn;				// obrot galka na stronie, od -100 (lewo) do 100

void Sys_SendKeyEvents (void)
{
	static int64_t	last;
	int64_t			now;
	unsigned		mask, change;
	int				i, key, speed;

	now = board_time_us ();

	// SCR_ModalMessage() czeka na klawisz w ciasnej petli -- oddaj wtedy procesor
	if (now - last < 1000)
		board_delay_ms (1);
	last = now;

	mask = board_buttons ();

	// Przy galce bity LEWO i PRAWO sluza tylko w menu i do kroku w bok, obrot robi IN_Move()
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
		// STRAFE na stronie zostaje wlaczony po dotknieciu. Jesli wlaczono go w menu,
		// klawisz wysylamy dopiero po powrocie do gry.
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
		{	// puszczamy ten sam klawisz, nawet jesli w miedzyczasie otwarto menu
			key = heldkey[i];
			heldkey[i] = 0;
			Key_Event (key, false);
		}
	}
}

void IN_Init (void)
{
}

void IN_Shutdown (void)
{
}

void IN_Commands (void)
{
}

// Plynny obrot galka: przy pelnym wychyleniu tak szybki jak klawiszami
void IN_Move (usercmd_t *cmd)
{
	if (stickturn && key_dest == key_game && !cl.paused)
		cl.viewangles[YAW] = anglemod (cl.viewangles[YAW] - cl_yawspeed.value * host_frametime * stickturn / 100);
}
