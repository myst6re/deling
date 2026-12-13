/****************************************************************************
 ** Deling Final Fantasy VIII Field Editor
 ** Copyright (C) 2009-2024 Arzel Jérôme <myst6re@gmail.com>
 **
 ** This program is free software: you can redistribute it and/or modify
 ** it under the terms of the GNU General Public License as published by
 ** the Free Software Foundation, either version 3 of the License, or
 ** (at your option) any later version.
 **
 ** This program is distributed in the hope that it will be useful,
 ** but WITHOUT ANY WARRANTY; without even the implied warranty of
 ** MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 ** GNU General Public License for more details.
 **
 ** You should have received a copy of the GNU General Public License
 ** along with this program.  If not, see <http://www.gnu.org/licenses/>.
 ****************************************************************************/
#include "JsmHelpDialog.h"

struct OpcodeHelp {
	const char *name;
	const char *category;
	const char *signature;
	const char *description;
};

static const OpcodeHelp opcodeHelpData[] = {
	// -- Syntax --
	{"if / elsif / else / end", "Syntax", "if <condition> begin ... elsif <condition> begin ... else begin ... end",
	 "Conditional execution. The elsif and else blocks are optional, \"else if\" is the same as elsif. Conditions use ==, !=, >, <, >=, <=, and, or."},
	{"while / end", "Syntax", "while <condition> begin ... end",
	 "Loop while condition is true."},
	{"wait while", "Syntax", "wait while <condition>",
	 "Pause script until condition becomes false. Empty-body while loop."},
	{"wait forever", "Syntax", "wait forever",
	 "Pause script execution indefinitely."},
	{"forever / end", "Syntax", "forever ... end",
	 "Infinite loop."},
	{"repeat / until", "Syntax", "repeat ... until <condition> end",
	 "Execute body at least once, repeat until condition is true."},
	{"ret", "Syntax", "ret(mode)",
	 "Return from the current script. 8 is the normal return, also used by \"ret\" alone. "
	 "0 goes back to priority 0 and cancels the scripts waiting at the priorities above. "
	 "9 returns from a gosub."},
	{"Assignment", "Syntax", "variable = expression",
	 "Assign a value. Compound: +=, -=, *=, /=, %=, &=, |=, ^=, >>=, <<=."},
	{"Variables", "Syntax", "N_ubyte, N_uword, N_ulong, N_sbyte, N_sword, N_slong",
	 "Memory variables at address N. Type suffix sets read width and signedness."},
	{"Temp Variables", "Syntax", "temp_N",
	 "Temporary registers 0-7. Many opcodes store results in temp_0."},
	{"Model Reference", "Syntax", "model_N", "Entity/model reference by index."},
	{"Constants", "Syntax", "text_N, map_N, item_N, magic_N, KeyCancel, squall, etc.",
	 "Named constants that resolve to numeric values. See the Characters, Keys, and Resources categories for full listings."},

	// -- Character Constants --
	{"Squall", "Characters", "Squall = 0", "Main protagonist."},
	{"Zell", "Characters", "Zell = 1", "Martial artist party member."},
	{"Irvine", "Characters", "Irvine = 2", "Sharpshooter party member."},
	{"Quistis", "Characters", "Quistis = 3", "Instructor party member."},
	{"Rinoa", "Characters", "Rinoa = 4", "Rinoa Heartilly."},
	{"Selphie", "Characters", "Selphie = 5", "Selphie Tilmitt."},
	{"Seifer", "Characters", "Seifer = 6", "Seifer Almasy."},
	{"Edea", "Characters", "Edea = 7", "Edea Kramer."},
	{"Laguna", "Characters", "Laguna = 8", "Laguna Loire. Used in dream sequences."},
	{"Kiros", "Characters", "Kiros = 9", "Kiros Seagill. Used in dream sequences."},
	{"Ward", "Characters", "Ward = 10", "Ward Zabac. Used in dream sequences."},
	{"chara_N", "Characters", "chara_N (e.g. chara_1, chara_255)", "Reference to any character ID."},

	// -- Key Constants --
	{"KeyL2", "Keys", "KeyL2 = 0x1", "L2 button."},
	{"KeyR2", "Keys", "KeyR2 = 0x2", "R2 button."},
	{"KeyL1", "Keys", "KeyL1 = 0x4", "L1 button."},
	{"KeyR1", "Keys", "KeyR1 = 0x8", "R1 button."},
	{"KeyCancel", "Keys", "KeyCancel = 0x10 (16)", "Cancel / Triangle button."},
	{"KeyMenu", "Keys", "KeyMenu = 0x20 (32)", "Menu / Circle button."},
	{"KeyChoose", "Keys", "KeyChoose = 0x40 (64)", "Confirm / Cross button."},
	{"KeyCard", "Keys", "KeyCard = 0x80 (128)", "Card / Square button."},
	{"KeySelect", "Keys", "KeySelect = 0x100 (256)", "Select button."},
	{"KeyStart", "Keys", "KeyStart = 0x800 (2048)", "Start button."},
	{"KeyUp", "Keys", "KeyUp = 0x1000 (4096)", "D-pad up."},
	{"KeyRight", "Keys", "KeyRight = 0x2000 (8192)", "D-pad right."},
	{"KeyDown", "Keys", "KeyDown = 0x4000 (16384)", "D-pad down."},
	{"KeyLeft", "Keys", "KeyLeft = 0x8000 (32768)", "D-pad left."},

	// -- Resource Constants --
	{"text_N", "Resources", "text_N (e.g. text_0, text_5)", "Reference to a text entry in the field's MSD file. N is the text index."},
	{"map_N", "Resources", "map_N (e.g. map_100, map_256)", "Reference to a field map by ID. Used with mapjump and related opcodes."},
	{"item_N", "Resources", "item_N (e.g. item_1, item_32)", "Reference to an item by ID. "
	 "0=Empty, 1=Potion, 2=Potion+, 3=Hi-Potion, 4=Hi-Potion+, 5=X-Potion, 6=Mega-Potion, "
	 "7=Phoenix Down, 8=Mega-Phoenix, 9=Elixir, 10=Megalixir, 11=Antidote, 12=Soft, "
	 "13=Eyedrops, 14=Echo Screen, 15=Holy Water, 16=Remedy, 17=Remedy+, 18=Hero-Trial, "
	 "19=Hero, 20=Holy War-Trial, 21=Holy War, 22=Shell Stone, 23=Protect Stone, "
	 "24=Aura Stone, 25=Death Stone, 26=Holy Stone, 27=Flare Stone, 28=Meteor Stone, "
	 "29=Ultima Stone, 30=Gysahl Greens, 31=Phoenix Pinion, 32=Friendship."},
	{"magic_N", "Resources", "magic_N (e.g. magic_1, magic_20)", "Reference to a magic spell by ID. "
	 "0=Empty, 1=Fire, 2=Fira, 3=Firaga, 4=Blizzard, 5=Blizzara, 6=Blizzaga, "
	 "7=Thunder, 8=Thundara, 9=Thundaga, 10=Water, 11=Aero, 12=Bio, 13=Demi, "
	 "14=Holy, 15=Flare, 16=Meteor, 17=Quake, 18=Tornado, 19=Ultima, 20=Apocalypse, "
	 "21=Cure, 22=Cura, 23=Curaga, 24=Life, 25=Full-Life, 26=Regan, 27=Esuna, "
	 "28=Dispel, 29=Protect, 30=Shell, 31=Reflect, 32=Aura, 33=Double, 34=Triple, "
	 "35=Haste, 36=Slow, 37=Stop, 38=Blind, 39=Confuse, 40=Sleep, 41=Silence, "
	 "42=Break, 43=Death, 44=Drain, 45=Pain, 46=Berserk, 47=Float, 48=Zombie, "
	 "49=Meltdown, 50=Scan, 51=Full-Cure, 52=Wall, 53=Rapture, 54=Percent, "
	 "55=Catastrophe, 56=The End."},

	// -- Flow Control --
	{"nop", "Flow Control", "nop()",
	 "Does nothing, but does not move on either: a script that reaches it is stuck there."},
	{"halt", "Flow Control", "halt()",
	 "Stops the current script forever, while the entity keeps answering requests."},
	{"wait", "Flow Control", "wait(frames)",
	 "Pauses the script for a number of frames. frames: Number of frames. The field runs at 30 frames per "
	 "second."},
	{"debug", "Flow Control", "debug()",
	 "Development leftover. It sets a flag that nothing reads."},

	// -- Script Execution --
	{"req", "Script Execution", "req(entity, priority, scriptID)",
	 "Asks another entity to run one of its scripts, without waiting. entity: Entity ID in the field. "
	 "priority: 1 to 7. scriptID: ID of the script to run: the number in its lbl()."},
	{"reqsw", "Script Execution", "reqsw(entity, priority, scriptID)",
	 "Asks another entity to run one of its scripts and waits until it starts. entity: Entity ID in the "
	 "field. priority: 1 to 7. scriptID: ID of the script to run: the number in its lbl()."},
	{"reqew", "Script Execution", "reqew(entity, priority, scriptID)",
	 "Asks another entity to run one of its scripts and waits until it ends. entity: Entity ID in the "
	 "field. priority: 1 to 7. scriptID: ID of the script to run: the number in its lbl()."},
	{"preq", "Script Execution", "preq(partySlot, priority, scriptNumber)",
	 "Asks a party member to run one of its scripts, without waiting. partySlot: 0, 1 or 2: the party "
	 "member, whoever it is. priority: 1 to 7. scriptNumber: Position of the script inside the entity, not "
	 "its ID."},
	{"preqsw", "Script Execution", "preqsw(partySlot, priority, scriptNumber)",
	 "Asks a party member to run one of its scripts and waits until it starts. partySlot: 0, 1 or 2: the "
	 "party member, whoever it is. priority: 1 to 7. scriptNumber: Position of the script inside the "
	 "entity, not its ID."},
	{"preqew", "Script Execution", "preqew(partySlot, priority, scriptNumber)",
	 "Asks a party member to run one of its scripts and waits until it ends. partySlot: 0, 1 or 2: the "
	 "party member, whoever it is. priority: 1 to 7. scriptNumber: Position of the script inside the "
	 "entity, not its ID."},

	// -- Entity Control --
	{"unuse", "Entity", "unuse()",
	 "Removes the entity from the field. It only works in the first script of the entity."},
	{"use", "Entity", "use()",
	 "Marks the entity as used in the field. It undoes unuse(), or the removal done by setpc()."},
	{"show", "Entity", "show()",
	 "Makes a hidden entity visible again."},
	{"hide", "Entity", "hide()",
	 "Makes the entity invisible. It no longer blocks the way and cannot be talked to or pushed."},
	{"throughon", "Entity", "throughon()",
	 "Lets the player and other entities walk through this one."},
	{"throughoff", "Entity", "throughoff()",
	 "Makes this entity block the way again."},
	{"talkon", "Entity", "talkon()",
	 "Lets the player talk to this entity."},
	{"talkoff", "Entity", "talkoff()",
	 "Prevents the player from talking to this entity."},
	{"pushon", "Entity", "pushon()",
	 "Lets the player start the push script of this entity by walking into it."},
	{"pushoff", "Entity", "pushoff()",
	 "Walking into this entity no longer starts its push script."},
	{"istouch", "Entity", "istouch(entity)",
	 "Tests whether another entity is close to this one. entity: ID of the other entity, pushed with "
	 "pshac(). Result: temp_0: 1 if close, 0 if not."},
	{"talkradius", "Entity", "talkradius(distance)",
	 "Sets how close the player must be to talk to this entity. distance: World units, measured from the "
	 "edge of the player's push radius. 128 by default."},
	{"pushradius", "Entity", "pushradius(radius)",
	 "Sets the size of the entity for collisions and for its push script. radius: World units. 48 by "
	 "default."},
	{"actormode", "Entity", "actormode(mode)",
	 "Makes the model of this entity semi-transparent, or hides the gunblade it holds. mode: See the list "
	 "in the FF8 Modding Wiki."},
	{"whoami", "Entity", "whoami(character)",
	 "During a Laguna dream, tells which party member is behind a character. character: Character ID: 0 "
	 "Squall, 1 Zell, 2 Irvine, 3 Quistis, 4 Rinoa, 5 Selphie, 6 Seifer, 7 Edea, 8 Laguna, 9 Kiros, 10 "
	 "Ward. Result: temp_0: character ID of the party member, or 255."},

	// -- Positioning --
	{"set", "Positioning", "set(triangle, x, y)",
	 "Places the entity at a point of the walkmesh. The height is found by the engine. triangle: Walkmesh "
	 "triangle the entity stands on at that point. x: World X coordinate. y: World Y coordinate."},
	{"set3", "Positioning", "set3(triangle, x, y, z)",
	 "Places the entity at a point, with its height. triangle: Walkmesh triangle the entity stands on at "
	 "that point. x: World X coordinate. y: World Y coordinate. z: World Z coordinate (height)."},
	{"idlock", "Positioning", "idlock(triangle)",
	 "Closes a walkmesh triangle: nothing can walk onto it. triangle: Walkmesh triangle ID, 0 to 511."},
	{"idunlock", "Positioning", "idunlock(triangle)",
	 "Opens a walkmesh triangle closed by idlock(). triangle: Walkmesh triangle ID, 0 to 511."},
	{"dir", "Positioning", "dir(angle)",
	 "Turns the entity at once to a direction. angle: 256 is a full turn. 0 faces -Y, 64 +X, 128 +Y and "
	 "192 -X."},
	{"dirp", "Positioning", "dirp(x, y, z)",
	 "Turns the entity towards a point. x: World X coordinate. y: World Y coordinate. z: World Z "
	 "coordinate (height)."},
	{"dira", "Positioning", "dira(entity)",
	 "Turns the entity at once towards another entity. entity: ID of the entity to face, pushed with "
	 "pshac()."},
	{"pdira", "Positioning", "pdira(partySlot)",
	 "Turns the entity at once towards a party member. partySlot: 0, 1 or 2."},
	{"getinfo", "Positioning", "getinfo()",
	 "Reads the position, direction and speed of this entity. Result: in the temporary registers."},
	{"pgetinfo", "Positioning", "pgetinfo(partySlot)",
	 "Reads the position, direction and speed of a party member. partySlot: 0, 1 or 2. Result: in the "
	 "temporary registers."},
	{"facedira", "Positioning", "facedira(entity, duration)",
	 "Turns the head towards the head of another entity. The body does not move. entity: ID of the entity "
	 "to look at, pushed with pshac(). duration: Number of frames."},
	{"facedirp", "Positioning", "facedirp(partySlot, duration)",
	 "Turns the head towards the head of a party member. The body does not move. partySlot: 0, 1 or 2. "
	 "duration: Number of frames."},
	{"facedirlimit", "Positioning", "facedirlimit(xLimit, yLimit, zLimit)",
	 "Sets how far the head of this entity can turn, so that it stays natural. xLimit: Largest angle "
	 "around each axis, 256 for a full turn. 42 by default."},
	{"facediroff", "Positioning", "facediroff(duration)",
	 "Turns the head back to the position given by the animation. duration: Number of frames."},
	{"facedirinit", "Positioning", "facedirinit()",
	 "Prepares the head of this entity for the other head opcodes."},
	{"facedir", "Positioning", "facedir(x, y, z, duration)",
	 "Turns the head towards a point. The body does not move. x: World X coordinate. y: World Y "
	 "coordinate. z: World Z coordinate (height). duration: Number of frames."},
	{"facediri", "Positioning", "facediri(xAngle, yAngle, zAngle, duration)",
	 "Turns the head to given angles. The body does not move. xAngle: Angles of the head, 256 for a full "
	 "turn. duration: Number of frames."},
	{"rfacedir", "Positioning", "rfacedir(x, y, z, duration)",
	 "Turns the head towards a point. The script does not wait. x: World X coordinate. y: World Y "
	 "coordinate. z: World Z coordinate (height). duration: Number of frames."},
	{"rfacedira", "Positioning", "rfacedira(entity, duration)",
	 "Turns the head towards the head of another entity. The script does not wait. entity: ID of the "
	 "entity to look at, pushed with pshac(). duration: Number of frames."},
	{"rfacedirp", "Positioning", "rfacedirp(partySlot, duration)",
	 "Turns the head towards the head of a party member. The script does not wait. partySlot: 0, 1 or 2. "
	 "duration: Number of frames."},
	{"rfacediri", "Positioning", "rfacediri(xAngle, yAngle, zAngle, duration)",
	 "Turns the head to given angles. The script does not wait. xAngle: Angles of the head, 256 for a full "
	 "turn. duration: Number of frames."},
	{"rfacediroff", "Positioning", "rfacediroff(duration)",
	 "Turns the head back to the position given by the animation. The script does not wait. duration: "
	 "Number of frames."},
	{"facedirsync", "Positioning", "facedirsync()",
	 "Waits until the head has finished turning."},

	// -- Movement --
	{"mspeed", "Movement", "mspeed(speed)",
	 "Sets how fast the entity moves. speed: 256 is 1 world unit per frame."},
	{"move", "Movement", "move(x, y, z, stopDistance)",
	 "Makes the entity walk or run to a point, with its animation. x: World X coordinate. y: World Y "
	 "coordinate. z: World Z coordinate (height). stopDistance: The entity stops this far from the target, "
	 "plus its own push radius. 0 goes to the exact point."},
	{"movea", "Movement", "movea(entity, stopDistance)",
	 "Makes the entity walk or run to another entity, even if that one moves. entity: ID of the entity to "
	 "go to, pushed with pshac(). stopDistance: The entity stops this far from the target, plus its own "
	 "push radius. 0 goes to the exact point."},
	{"pmovea", "Movement", "pmovea(partySlot, stopDistance)",
	 "Makes the entity walk or run to a party member, even if they move. partySlot: 0, 1 or 2. "
	 "stopDistance: The entity stops this far from the target, plus its own push radius. 0 goes to the "
	 "exact point."},
	{"cmove", "Movement", "cmove(x, y, z, stopDistance)",
	 "Moves the entity to a point without changing its animation or the direction it faces. x: World X "
	 "coordinate. y: World Y coordinate. z: World Z coordinate (height). stopDistance: The entity stops "
	 "this far from the target, plus its own push radius. 0 goes to the exact point."},
	{"fmove", "Movement", "fmove(x, y, z, stopDistance)",
	 "Moves the entity to a point. It faces the way it goes, but its animation does not change. x: World X "
	 "coordinate. y: World Y coordinate. z: World Z coordinate (height). stopDistance: The entity stops "
	 "this far from the target, plus its own push radius. 0 goes to the exact point."},
	{"movesync", "Movement", "movesync()",
	 "Waits until the entity arrives, after a movement that does not wait."},
	{"moveflush", "Movement", "moveflush()",
	 "Forgets the movement this script has interrupted, then stops the script like halt()."},
	{"jump", "Movement", "jump(triangle, x, y, duration)",
	 "Makes the entity jump in an arc to a point of the walkmesh. triangle: Walkmesh triangle of the "
	 "landing point. x: World X coordinate. y: World Y coordinate. duration: Length of the jump in frames."},
	{"jump3", "Movement", "jump3(triangle, x, y, z, duration)",
	 "Makes the entity jump in an arc to a point of the walkmesh. The height argument is ignored. "
	 "triangle: Walkmesh triangle of the landing point. x: World X coordinate. y: World Y coordinate. z: "
	 "Ignored. The engine replaces it with the height of the triangle. duration: Length of the jump in "
	 "frames."},
	{"pjumpa", "Movement", "pjumpa(partySlot, duration)",
	 "Makes the entity jump in an arc to where a party member stands. partySlot: 0, 1 or 2. duration: "
	 "Length of the jump in frames."},
	{"ladderup", "Movement", "ladderup(triangle, x, y, z, animation)",
	 "Moves the entity up a ladder in a straight line, with an animation. triangle: Walkmesh triangle at "
	 "the end of the ladder. x: World X coordinate. y: World Y coordinate. z: World Z coordinate (height). "
	 "animation: Animation played while climbing."},
	{"ladderdown", "Movement", "ladderdown(triangle, x, y, z, animation)",
	 "Moves the entity down a ladder in a straight line, with an animation. triangle: Walkmesh triangle at "
	 "the end of the ladder. x: World X coordinate. y: World Y coordinate. z: World Z coordinate (height). "
	 "animation: Animation played while climbing."},
	{"ladderup2", "Movement", "ladderup2(triangle, x1, y1, z1, x2, y2, z2, x3, y3, z3)",
	 "Moves the entity up a ladder in three parts: getting on, climbing, getting off. triangle: Walkmesh "
	 "triangle where the entity gets off. x1: Where the entity steps onto the ladder. x2: Other end of the "
	 "ladder. x3: Where the entity steps off."},
	{"ladderdown2", "Movement", "ladderdown2(triangle, x1, y1, z1, x2, y2, z2, x3, y3, z3)",
	 "Moves the entity down a ladder in three parts: getting on, climbing, getting off. triangle: Walkmesh "
	 "triangle where the entity gets off. x1: Where the entity steps onto the ladder. x2: Other end of the "
	 "ladder. x3: Where the entity steps off."},
	{"ladderanime", "Movement", "ladderanime(bottom, top, climb)",
	 "Sets the three animations used by ladderup2() and ladderdown2(). bottom: Animation for getting on or "
	 "off at the bottom. top: Animation for getting on or off at the top. climb: Animation played while "
	 "climbing."},
	{"rmove", "Movement", "rmove(x, y, z, stopDistance)",
	 "Makes the entity walk or run to a point, with its animation. The script does not wait. x: World X "
	 "coordinate. y: World Y coordinate. z: World Z coordinate (height). stopDistance: The entity stops "
	 "this far from the target, plus its own push radius. 0 goes to the exact point."},
	{"rmovea", "Movement", "rmovea(entity, stopDistance)",
	 "Makes the entity walk or run to where another entity stands. The script does not wait. entity: ID of "
	 "the entity to go to, pushed with pshac(). stopDistance: The entity stops this far from the target, "
	 "plus its own push radius. 0 goes to the exact point."},
	{"rpmovea", "Movement", "rpmovea(partySlot, stopDistance)",
	 "Makes the entity walk or run to where a party member stands. The script does not wait. partySlot: 0, "
	 "1 or 2. stopDistance: The entity stops this far from the target, plus its own push radius. 0 goes to "
	 "the exact point."},
	{"rcmove", "Movement", "rcmove(x, y, z, stopDistance)",
	 "Moves the entity to a point without changing its animation or the direction it faces. The script "
	 "does not wait. x: World X coordinate. y: World Y coordinate. z: World Z coordinate (height). "
	 "stopDistance: The entity stops this far from the target, plus its own push radius. 0 goes to the "
	 "exact point."},
	{"rfmove", "Movement", "rfmove(x, y, z, stopDistance)",
	 "Moves the entity to a point. It faces the way it goes, but its animation does not change. The script "
	 "does not wait. x: World X coordinate. y: World Y coordinate. z: World Z coordinate (height). "
	 "stopDistance: The entity stops this far from the target, plus its own push radius. 0 goes to the "
	 "exact point."},
	{"fmovea", "Movement", "fmovea(entity, stopDistance)",
	 "Moves the entity to another entity. It faces the way it goes, but its animation does not change. "
	 "entity: ID of the entity to go to, pushed with pshac(). stopDistance: The entity stops this far from "
	 "the target, plus its own push radius. 0 goes to the exact point."},
	{"fmovep", "Movement", "fmovep(partySlot, stopDistance)",
	 "Moves the entity to a party member. It faces the way it goes, but its animation does not change. "
	 "partySlot: 0, 1 or 2. stopDistance: The entity stops this far from the target, plus its own push "
	 "radius. 0 goes to the exact point."},
	{"movecancel", "Movement", "movecancel(entity)",
	 "Stops the movement of another entity, or of this one. entity: ID of the entity to stop, pushed with "
	 "pshac()."},
	{"pmovecancel", "Movement", "pmovecancel(partySlot)",
	 "Stops the movement of a party member. partySlot: 0, 1 or 2."},
	{"maccel", "Movement", "maccel(x, y, z, stopDistance, finalSpeed)",
	 "Moves the entity to a point while its speed goes up or down to a given value. x: World X coordinate. "
	 "y: World Y coordinate. z: World Z coordinate (height). stopDistance: The entity stops this far from "
	 "the target, plus its own push radius. 0 goes to the exact point. finalSpeed: Speed reached near the "
	 "point. 256 is 1 world unit per frame."},
	{"mlimit", "Movement", "mlimit(limit)",
	 "Sets how fast the entity can turn while it moves, so that it takes curves. limit: Largest change of "
	 "direction in one frame, 256 for a full turn. 0 for no limit."},

	// -- Turning --
	{"cturnr", "Turning", "cturnr(angle, duration)",
	 "Turns the entity to an angle, starting and ending slowly. angle: 256 is a full turn. 0 faces -Y, 64 "
	 "+X, 128 +Y and 192 -X. duration: Length of the turn in frames."},
	{"cturnl", "Turning", "cturnl(angle, duration)",
	 "Turns the entity to an angle, starting and ending slowly. angle: 256 is a full turn. 0 faces -Y, 64 "
	 "+X, 128 +Y and 192 -X. duration: Length of the turn in frames."},
	{"lturnr", "Turning", "lturnr(angle, duration)",
	 "Turns the entity to an angle, at constant speed. angle: 256 is a full turn. 0 faces -Y, 64 +X, 128 "
	 "+Y and 192 -X. duration: Length of the turn in frames."},
	{"lturnl", "Turning", "lturnl(angle, duration)",
	 "Turns the entity to an angle, at constant speed. angle: 256 is a full turn. 0 faces -Y, 64 +X, 128 "
	 "+Y and 192 -X. duration: Length of the turn in frames."},
	{"cturn", "Turning", "cturn(entity, duration)",
	 "Turns the entity towards another entity, starting and ending slowly. entity: ID of the entity to "
	 "face, pushed with pshac(). duration: Length of the turn in frames."},
	{"lturn", "Turning", "lturn(entity, duration)",
	 "Turns the entity towards another entity, at constant speed. entity: ID of the entity to face, pushed "
	 "with pshac(). duration: Length of the turn in frames."},
	{"pcturn", "Turning", "pcturn(partySlot, duration)",
	 "Turns the entity towards a party member, starting and ending slowly. partySlot: 0, 1 or 2. duration: "
	 "Length of the turn in frames."},
	{"plturn", "Turning", "plturn(partySlot, duration)",
	 "Turns the entity towards a party member, at constant speed. partySlot: 0, 1 or 2. duration: Length "
	 "of the turn in frames."},

	// -- Model / Animation --
	{"setmodel", "Animation", "setmodel(model)",
	 "Chooses the 3D model of the entity. model: Index of the model in the chara.one of the field, from 0. "
	 "-1 means no model."},
	{"setpc", "Animation", "setpc(character)",
	 "Tells which playable character this entity is. character: 0 Squall, 1 Zell, 2 Irvine, 3 Quistis, 4 "
	 "Rinoa, 5 Selphie, 6 Seifer, 7 Edea, 8 Laguna, 9 Kiros, 10 Ward."},
	{"baseanime", "Animation", "baseanime(idle, run, walk)",
	 "Sets the idle, walk and run animations of the entity. idle: Animation played when standing still. "
	 "run: Animation played when running. walk: Animation played when walking."},
	{"anime", "Animation", "anime(animation)",
	 "Plays an animation, then goes back to its idle animation. The script waits for the end. animation: "
	 "Animation ID of the model."},
	{"animekeep", "Animation", "animekeep(animation)",
	 "Plays an animation, then stays on the last frame. The script waits for the end. animation: Animation "
	 "ID of the model."},
	{"canime", "Animation", "canime(animation, lastFrame, firstFrame)",
	 "Plays the chosen frames of an animation, then goes back to its idle animation. The script waits for "
	 "the end. animation: Animation ID of the model. lastFrame: Last frame to play, from 1. firstFrame: "
	 "First frame to play, from 1."},
	{"canimekeep", "Animation", "canimekeep(animation, lastFrame, firstFrame)",
	 "Plays the chosen frames of an animation, then stays on the last frame. The script waits for the end. "
	 "animation: Animation ID of the model. lastFrame: Last frame to play, from 1. firstFrame: First frame "
	 "to play, from 1."},
	{"ranime", "Animation", "ranime(animation)",
	 "Plays an animation, then goes back to its idle animation. The script does not wait. animation: "
	 "Animation ID of the model."},
	{"ranimekeep", "Animation", "ranimekeep(animation)",
	 "Plays an animation, then stays on the last frame. The script does not wait. animation: Animation ID "
	 "of the model."},
	{"rcanime", "Animation", "rcanime(animation, lastFrame, firstFrame)",
	 "Plays the chosen frames of an animation, then goes back to its idle animation. The script does not "
	 "wait. animation: Animation ID of the model. lastFrame: Last frame to play, from 1. firstFrame: First "
	 "frame to play, from 1."},
	{"rcanimekeep", "Animation", "rcanimekeep(animation, lastFrame, firstFrame)",
	 "Plays the chosen frames of an animation, then stays on the last frame. The script does not wait. "
	 "animation: Animation ID of the model. lastFrame: Last frame to play, from 1. firstFrame: First frame "
	 "to play, from 1."},
	{"ranimeloop", "Animation", "ranimeloop(animation)",
	 "Plays an animation, and repeats it. The script does not wait. animation: Animation ID of the model."},
	{"rcanimeloop", "Animation", "rcanimeloop(animation, lastFrame, firstFrame)",
	 "Plays the chosen frames of an animation, and repeats it. The script does not wait. animation: "
	 "Animation ID of the model. lastFrame: Last frame to play, from 1. firstFrame: First frame to play, "
	 "from 1."},
	{"animesync", "Animation", "animesync()",
	 "Waits until the current animation of the entity has ended."},
	{"animestop", "Animation", "animestop()",
	 "Stops the current animation and goes back to the idle one."},
	{"animespeed", "Animation", "animespeed(speed)",
	 "Sets the speed of the animations of the entity. speed: 16 is the normal speed, one animation frame "
	 "for each frame of the game. 8 is half, 32 double."},
	{"footstep", "Animation", "footstep(secondFoot, firstFoot)",
	 "Chooses the footstep sounds of the entity, for example for grass or metal. secondFoot: Index in the "
	 ".sfx list of the field. firstFoot: Index in the same list."},

	// -- Messages / Dialog --
	{"mesw", "Messages", "mesw(window, text)",
	 "Shows a message in a window and waits until the player closes it. window: Message window, 0 to 7. "
	 "Several can be open at the same time. text: Index in the .msd of the field."},
	{"mes", "Messages", "mes(window, text)",
	 "Shows a message that stays until the script closes it. The script does not wait. window: Message "
	 "window, 0 to 7. Several can be open at the same time. text: Index in the .msd of the field."},
	{"messync", "Messages", "messync(window)",
	 "Lets the player close a message shown by mes() or ames(), and waits for it. window: Message window, "
	 "0 to 7."},
	{"mesvar", "Messages", "mesvar(variable, value)",
	 "Gives a number to show in the next messages. variable: 0 to 7. value: Number to show."},
	{"ask", "Messages", "ask(window, text, firstLine, lastLine, defaultLine, cancelLine)",
	 "Shows a message with choices and waits for the answer. window: Message window, 0 to 7. Several can "
	 "be open at the same time. text: Index in the .msd of the field. firstLine: Line of the text holding "
	 "the first choice, from 0. lastLine: Line of the last choice. defaultLine: Line selected at the "
	 "start. cancelLine: Line chosen when the player presses cancel. Result: temp_0: the choice, from 0."},
	{"winsize", "Messages", "winsize(window, x, y, width, height)",
	 "Sets the position and size of a message window, for mesw(), mes() and ask(). window: Message window, "
	 "0 to 7. Several can be open at the same time. x: Left of the window, on a 320 x 224 screen. y: Top "
	 "of the window."},
	{"winclose", "Messages", "winclose(window)",
	 "Closes a message window. window: Message window, 0 to 7."},
	{"amesw", "Messages", "amesw(window, text, x, y)",
	 "Shows a message and waits until the player closes it. This is the usual dialogue opcode. window: "
	 "Message window, 0 to 7. Several can be open at the same time. text: Index in the .msd of the field. "
	 "x: Left of the window, on a 320 x 224 screen. y: Top of the window."},
	{"ames", "Messages", "ames(window, text, x, y)",
	 "Shows a message that stays until the script closes it. The script does not wait. window: Message "
	 "window, 0 to 7. Several can be open at the same time. text: Index in the .msd of the field. x: Left "
	 "of the window, on a 320 x 224 screen. y: Top of the window."},
	{"aask", "Messages", "aask(window, text, firstLine, lastLine, defaultLine, cancelLine, x, y)",
	 "Shows a message with choices and waits for the answer. This is the usual question opcode. window: "
	 "Message window, 0 to 7. Several can be open at the same time. text: Index in the .msd of the field. "
	 "firstLine: Line of the text holding the first choice, from 0. lastLine: Line of the last choice. "
	 "defaultLine: Line selected at the start. cancelLine: Line chosen when the player presses cancel. x: "
	 "Left of the window, on a 320 x 224 screen. y: Top of the window. Result: temp_0: the choice, from 0."},
	{"setmesspeed", "Messages", "setmesspeed(window, speed)",
	 "Sets the speed of the text of a window. window: Message window, 0 to 7. speed: Higher is faster."},
	{"mesmode", "Messages", "mesmode(window, style, textBrightness)",
	 "Sets how the next messages of a window look. window: Message window, 0 to 7. Several can be open at "
	 "the same time. style: 0 normal window, 1 transparent window, 2 text without window. textBrightness: "
	 "4096 is the normal one, 0 is black."},
	{"ramesw", "Messages", "ramesw(window, text, x, y)",
	 "Shows a message without waiting. The player closes it when they want. window: Message window, 0 to "
	 "7. Several can be open at the same time. text: Index in the .msd of the field. x: Left of the "
	 "window, on a 320 x 224 screen. y: Top of the window."},

	// -- Player Control --
	{"ucon", "Player Control", "ucon()",
	 "Gives control back to the player and enables the menu."},
	{"ucoff", "Player Control", "ucoff()",
	 "Takes control away from the player and disables the menu. Used at the start of every scene."},
	{"keyscan", "Player Control", "keyscan(buttons)",
	 "Tests whether a button is held down. buttons: Sum of the buttons to test. Result: temp_0: 1 or 0."},
	{"keyon", "Player Control", "keyon(buttons)",
	 "Tests whether a button has just been pressed. buttons: Sum of the buttons to test. Result: temp_0: 1 "
	 "or 0."},
	{"keyscan2", "Player Control", "keyscan2(buttons)",
	 "Tests whether a button is held down, whatever the player's button settings. buttons: Sum of the "
	 "buttons to test. Result: temp_0: 1 or 0."},
	{"keyon2", "Player Control", "keyon2(buttons)",
	 "Tests whether a button has just been pressed, whatever the player's button settings. buttons: Sum of "
	 "the buttons to test. Result: temp_0: 1 or 0."},

	// -- Lines / Triggers --
	{"setline", "Lines", "setline(x1, y1, z1, x2, y2, z2)",
	 "Places the line that starts the scripts of a line entity when the player reaches it, and turns it "
	 "on. x1: First end of the line. x2: Other end of the line."},
	{"lineon", "Lines", "lineon()",
	 "Turns the trigger line of this entity on."},
	{"lineoff", "Lines", "lineoff()",
	 "Turns the trigger line of this entity off: the player no longer starts its scripts."},

	// -- Map Transitions --
	{"mapjump", "Map Transitions", "mapjump(triangle, field, x, y, facing)",
	 "Leaves the field and loads another one. triangle: Walkmesh triangle to arrive on, in the destination "
	 "field. 32767 means triangle 0, with the player placed at its centre. field: Destination field ID, a "
	 "0-based line of maplist. x: World X of the arrival point. 32767 means the centre of the triangle. y: "
	 "World Y of the arrival point. facing: Direction of the player on arrival, 0 to 255, see dir()."},
	{"mapjump3", "Map Transitions", "mapjump3(triangle, field, x, y, unused, facing)",
	 "Leaves the field and loads another one. The height it takes is ignored. triangle: Walkmesh triangle "
	 "to arrive on, in the destination field. 32767 means triangle 0, with the player placed at its "
	 "centre. field: Destination field ID, a 0-based line of maplist. x: World X of the arrival point. "
	 "32767 means the centre of the triangle. y: World Y of the arrival point. unused: Stored but never "
	 "read on PC. Scripts give the height of the arrival point. facing: Direction of the player on "
	 "arrival, 0 to 255, see dir()."},
	{"mapjumpo", "Map Transitions", "mapjumpo(field, triangle)",
	 "Leaves the field and loads another one, placing the player at the centre of a triangle. field: "
	 "Destination field ID, a 0-based line of maplist. triangle: Walkmesh triangle to arrive on."},
	{"mapjumpon", "Map Transitions", "mapjumpon()",
	 "Lets the player leave the field through its exits again."},
	{"mapjumpoff", "Map Transitions", "mapjumpoff()",
	 "Prevents the player from leaving the field by walking through its exits."},
	{"discjump", "Map Transitions", "discjump(triangle, field, x, y, unused, facing)",
	 "Asks for another disc, then loads a field. triangle: Walkmesh triangle to arrive on, in the "
	 "destination field. 32767 means triangle 0, with the player placed at its centre. field: Destination "
	 "field ID, a 0-based line of maplist. x: World X of the arrival point. 32767 means the centre of the "
	 "triangle. y: World Y of the arrival point. unused: Stored but never read on PC. Scripts give the "
	 "height of the arrival point. facing: Direction of the player on arrival, 0 to 255, see dir()."},
	{"disc", "Map Transitions", "disc(disc)",
	 "Sets the disc the game asks for at the next discjump(). disc: 1 to 4."},
	{"worldmapjump", "Map Transitions", "worldmapjump(locationOrRail, vehicle, arrival)",
	 "Leaves the field and goes to the world map. locationOrRail: Place of arrival. On a ride, the track "
	 "in rail.obj: the value modulo 14 is the track, and 14 or more runs it backwards. vehicle: Vehicle of "
	 "the party on the world map: 16 to 22 train, 32 to 40 car, 64 to 66 boat. arrival: On a ride, the "
	 "wm2field.tbl entrance the party enters at the end. -1 for none."},
	{"premapjump", "Map Transitions", "premapjump(field, x, y, z)",
	 "Tells the engine where an exit made by a script leads, without jumping. It has no effect on PC. "
	 "field: Destination field ID. x: Where the exit is."},

	// -- Camera / Scrolling --
	{"dscroll", "Camera", "dscroll(x, y)",
	 "Moves the camera to a position, at once. x: Horizontal position in pixels. y: Vertical position in "
	 "pixels."},
	{"lscroll", "Camera", "lscroll(x, y, duration)",
	 "Moves the camera to a position, at constant speed. x: Horizontal position in pixels. y: Vertical "
	 "position in pixels. duration: Number of frames."},
	{"cscroll", "Camera", "cscroll(x, y, duration)",
	 "Moves the camera to a position, starting and ending slowly. x: Horizontal position in pixels. y: "
	 "Vertical position in pixels. duration: Number of frames."},
	{"dscrolla", "Camera", "dscrolla(entity)",
	 "Moves the camera to an entity, at once. entity: ID of the entity to follow, pushed with pshac()."},
	{"lscrolla", "Camera", "lscrolla(entity, duration)",
	 "Moves the camera to an entity, at constant speed. entity: ID of the entity to follow, pushed with "
	 "pshac(). duration: Number of frames."},
	{"cscrolla", "Camera", "cscrolla(entity, duration)",
	 "Moves the camera to an entity, starting and ending slowly. entity: ID of the entity to follow, "
	 "pushed with pshac(). duration: Number of frames."},
	{"scrollsync", "Camera", "scrollsync()",
	 "Waits until the camera has finished moving."},
	{"dscrollp", "Camera", "dscrollp(partySlot)",
	 "Moves the camera to a party member, at once. partySlot: 0, 1 or 2."},
	{"lscrollp", "Camera", "lscrollp(partySlot, duration)",
	 "Moves the camera to a party member, at constant speed. partySlot: 0, 1 or 2. duration: Number of "
	 "frames."},
	{"cscrollp", "Camera", "cscrollp(partySlot, duration)",
	 "Moves the camera to a party member, starting and ending slowly. partySlot: 0, 1 or 2. duration: "
	 "Number of frames."},
	{"dscroll2", "Camera", "dscroll2(layer, x, y)",
	 "Moves one background layer to a position, at once. layer: Scroll layer, 0 to 7. Layer 0 is the "
	 "normal camera. x: Horizontal position in pixels. y: Vertical position in pixels."},
	{"lscroll2", "Camera", "lscroll2(layer, x, y, duration)",
	 "Moves one background layer to a position, at constant speed. layer: Scroll layer, 0 to 7. Layer 0 is "
	 "the normal camera. x: Horizontal position in pixels. y: Vertical position in pixels. duration: "
	 "Number of frames."},
	{"cscroll2", "Camera", "cscroll2(layer, x, y, duration)",
	 "Moves one background layer to a position, starting and ending slowly. layer: Scroll layer, 0 to 7. "
	 "Layer 0 is the normal camera. x: Horizontal position in pixels. y: Vertical position in pixels. "
	 "duration: Number of frames."},
	{"dscrolla2", "Camera", "dscrolla2(layer, entity)",
	 "Moves one background layer to an entity, at once. layer: Scroll layer, 0 to 7. Layer 0 is the normal "
	 "camera. entity: ID of the entity to follow, pushed with pshac()."},
	{"lscrolla2", "Camera", "lscrolla2(layer, entity, duration)",
	 "Moves one background layer to an entity, at constant speed. layer: Scroll layer, 0 to 7. Layer 0 is "
	 "the normal camera. entity: ID of the entity to follow, pushed with pshac(). duration: Number of "
	 "frames."},
	{"cscrolla2", "Camera", "cscrolla2(layer, entity, duration)",
	 "Moves one background layer to an entity, starting and ending slowly. layer: Scroll layer, 0 to 7. "
	 "Layer 0 is the normal camera. entity: ID of the entity to follow, pushed with pshac(). duration: "
	 "Number of frames."},
	{"dscrollp2", "Camera", "dscrollp2(layer, partySlot)",
	 "Moves one background layer to a party member, at once. layer: Scroll layer, 0 to 7. Layer 0 is the "
	 "normal camera. partySlot: 0, 1 or 2."},
	{"lscrollp2", "Camera", "lscrollp2(layer, partySlot, duration)",
	 "Moves one background layer to a party member, at constant speed. layer: Scroll layer, 0 to 7. Layer "
	 "0 is the normal camera. partySlot: 0, 1 or 2. duration: Number of frames."},
	{"cscrollp2", "Camera", "cscrollp2(layer, partySlot, duration)",
	 "Moves one background layer to a party member, starting and ending slowly. layer: Scroll layer, 0 to "
	 "7. Layer 0 is the normal camera. partySlot: 0, 1 or 2. duration: Number of frames."},
	{"scrollsync2", "Camera", "scrollsync2(layer)",
	 "Waits until a background layer has finished moving. layer: Scroll layer, 0 to 7. Layer 0 is the "
	 "normal camera."},
	{"scrollmode2", "Camera", "scrollmode2(layer, xOffset, yOffset, xRatio, yRatio)",
	 "Sets how a background layer follows the camera: this is the parallax effect. layer: Scroll layer, 0 "
	 "to 7. Layer 0 is the normal camera. xOffset: Pixels added to the horizontal position. yOffset: "
	 "Pixels added to the vertical position. xRatio: Part of the horizontal camera movement the layer "
	 "follows. 256 is all of it, 128 half, 0 none. yRatio: Same for the vertical movement."},
	{"dscroll3", "Camera", "dscroll3(layer, x, y)",
	 "Moves one background layer to a position, at once. The code does the same as dscroll2(). layer: "
	 "Scroll layer, 0 to 7. Layer 0 is the normal camera. x: Horizontal position in pixels. y: Vertical "
	 "position in pixels."},
	{"lscroll3", "Camera", "lscroll3(layer, startX, startY, endX, endY, duration)",
	 "Moves one background layer from a start position to an end position, at constant speed. layer: "
	 "Scroll layer, 0 to 7. Layer 0 is the normal camera. startX: Start position in pixels. endX: Final "
	 "position in pixels. duration: Number of frames."},
	{"cscroll3", "Camera", "cscroll3(layer, startX, startY, endX, endY, duration)",
	 "Moves one background layer from a start position to an end position, starting and ending slowly. "
	 "layer: Scroll layer, 0 to 7. Layer 0 is the normal camera. startX: Start position in pixels. endX: "
	 "Final position in pixels. duration: Number of frames."},
	{"scrollratio2", "Camera", "scrollratio2(layer, xRatio, yRatio)",
	 "Sets how much a background layer follows the camera. layer: Scroll layer, 0 to 7. Layer 0 is the "
	 "normal camera. xRatio: Part of the horizontal camera movement the layer follows. 256 is all of it, "
	 "128 half, 0 none. yRatio: Same for the vertical movement."},
	{"setcamera", "Camera", "setcamera(camera)",
	 "Chooses which camera of the field is used. camera: Index of the camera in the .ca file, 0 to 3."},
	{"setdcamera", "Camera", "setdcamera(disabled)",
	 "Turns the mask that hides characters behind the picture of a movie on or off. disabled: 1 no mask "
	 "(default), 0 use the .msk file."},
	{"doffset", "Camera", "doffset(x, y, z)",
	 "Draws the model at a distance from the entity. x: Offset in world units."},
	{"loffsets", "Camera", "loffsets(x1, y1, z1, x2, y2, z2, duration)",
	 "Moves the model offset from one value to another, at constant speed. x1: Start offset in world "
	 "units. x2: Final offset. duration: Number of frames."},
	{"coffsets", "Camera", "coffsets(x1, y1, z1, x2, y2, z2, duration)",
	 "Moves the model offset from one value to another, starting and ending slowly. x1: Start offset in "
	 "world units. x2: Final offset. duration: Number of frames."},
	{"loffset", "Camera", "loffset(x, y, z, duration)",
	 "Moves the model offset from the last one to a new one, at constant speed. x: Final offset in world "
	 "units. duration: Number of frames."},
	{"coffset", "Camera", "coffset(x, y, z, duration)",
	 "Moves the model offset from the last one to a new one, starting and ending slowly. x: Final offset "
	 "in world units. duration: Number of frames."},
	{"offsetsync", "Camera", "offsetsync()",
	 "Waits until the model offset has finished moving."},

	// -- Movies / FMV --
	{"movie", "Movies", "movie()",
	 "Starts the movie prepared by movieready()."},
	{"moviesync", "Movies", "moviesync()",
	 "Waits until the current movie ends."},
	{"movieready", "Movies", "movieready(movie, mode)",
	 "Prepares a movie, to be started by movie(). movie: Movie number on the current disc. mode: 0 or 1. "
	 "No effect on PC."},
	{"moviecut", "Movies", "moviecut()",
	 "Turns off every movie: movieready(), movie() and moviesync() then do nothing."},

	// -- Sound Effects --
	{"effectplay2", "Sound", "effectplay2(sound, volume, pan, channel)",
	 "Plays a sound effect from the sound list of the field. sound: Index in the .sfx list of the field, "
	 "from 0. volume: 0 to 127. pan: 0 left, 128 centre, 255 right. channel: Channel mask: one bit for "
	 "each channel (1, 2, 4, 8...). sestop() uses the same value."},
	{"effectplay", "Sound", "effectplay(sound, channel, pan, volume)",
	 "Plays a sound effect of the game, even if it is not in the sound list of the field. sound: Sound "
	 "number. channel: Channel mask, one bit for each channel. sestop() and the volume opcodes use the "
	 "same value. pan: 0 left, 128 centre, 255 right. volume: 0 to 127."},
	{"effectload", "Sound", "effectload(bank)",
	 "Chooses the ambient sound bank of the field. bank: Index in the list of sound banks."},
	{"sestop", "Sound", "sestop(channel)",
	 "Stops a sound effect. channel: Channel mask, one bit for each channel. sestop() and the volume "
	 "opcodes use the same value."},
	{"spuready", "Sound", "spuready(stream)",
	 "Starts a long sound that a scene follows, and resets its frame counter. stream: Number of the sound "
	 "stream."},
	{"spusync", "Sound", "spusync(frame)",
	 "Waits until a number of frames has passed since spuready(). frame: Frame to wait for, counted from "
	 "spuready(). 0 or -1 waits until the end of the sound."},

	// -- Music --
	{"musicload", "Music", "musicload(music)",
	 "Loads a music, without playing it. music: Music number."},
	{"musicchange", "Music", "musicchange()",
	 "Plays the music loaded by musicload() instead of the current one."},
	{"musicstop", "Music", "musicstop(channel)",
	 "Stops a music. channel: 0 for the main music, 1 for the second one (dualmusic())."},
	{"musicvol", "Music", "musicvol(channel, volume)",
	 "Sets the volume of a music. channel: 0 for the main music, 1 for the second one (dualmusic()). "
	 "volume: 0 to 127."},
	{"musicvoltrans", "Music", "musicvoltrans(channel, duration, volume)",
	 "Changes the volume of a music little by little. channel: 0 for the main music, 1 for the second one "
	 "(dualmusic()). duration: Number of frames. volume: Final volume, 0 to 127."},
	{"setbattlemusic", "Music", "setbattlemusic(music)",
	 "Chooses the music of the next battles. music: Music number."},
	{"allsevol", "Music", "allsevol(volume)",
	 "Sets the volume of every sound effect. volume: 0 to 127."},
	{"allsevoltrans", "Music", "allsevoltrans(duration, volume)",
	 "Changes the volume of every sound effect little by little. duration: Number of frames. volume: Final "
	 "volume, 0 to 127."},
	{"allsepos", "Music", "allsepos(pan)",
	 "Sets the left and right balance of every sound effect. pan: 0 left, 128 centre, 255 right."},
	{"allsepostrans", "Music", "allsepostrans(duration, pan)",
	 "Moves every sound effect to the left or to the right little by little. duration: Number of frames. "
	 "pan: Final pan: 0 left, 128 centre, 255 right."},
	{"sevol", "Music", "sevol(channel, volume)",
	 "Sets the volume of a sound effect. channel: Channel mask, one bit for each channel. sestop() and the "
	 "volume opcodes use the same value. volume: 0 to 127."},
	{"sevoltrans", "Music", "sevoltrans(channel, duration, volume)",
	 "Changes the volume of a sound effect little by little. channel: Channel mask, one bit for each "
	 "channel. sestop() and the volume opcodes use the same value. duration: Number of frames. volume: "
	 "Final volume, 0 to 127."},
	{"sepos", "Music", "sepos(channel, pan)",
	 "Sets the left and right balance of a sound effect. channel: Channel mask, one bit for each channel. "
	 "sestop() and the volume opcodes use the same value. pan: 0 left, 128 centre, 255 right."},
	{"sepostrans", "Music", "sepostrans(channel, duration, pan)",
	 "Moves a sound effect to the left or to the right little by little. channel: Channel mask, one bit "
	 "for each channel. sestop() and the volume opcodes use the same value. duration: Number of frames. "
	 "pan: Final pan: 0 left, 128 centre, 255 right."},

	// -- Visual Effects --
	{"fadeblack", "Visual", "fadeblack()",
	 "Turns the screen black at once. There is no fade."},
	{"fadein", "Visual", "fadein()",
	 "Fades the screen from black to the picture, in 16 frames."},
	{"fadeout", "Visual", "fadeout()",
	 "Fades the screen to black, in 32 frames."},
	{"fadesync", "Visual", "fadesync()",
	 "Waits until fadein() or fadeout() has finished."},
	{"shadelevel", "Visual", "shadelevel(level)",
	 "Sets how dark the round shadow under the entity is. level: 0 no shadow, 255 the darkest. 96 by "
	 "default."},
	{"fcolsub", "Visual", "fcolsub(red1, green1, blue1, red2, green2, blue2, duration)",
	 "Goes little by little from one colour to another, removed from the picture. This is the usual way to "
	 "fade to black and back. red1: Start colour, 0 to 255. red2: Final colour, 0 to 255. duration: Number "
	 "of frames."},
	{"setvibrate", "Visual", "setvibrate(pattern, priority)",
	 "Makes the controller vibrate. pattern: Index in the table of vibration patterns. priority: A "
	 "vibration can only replace one with the same priority or a lower one."},
	{"clear", "Visual", "clear()",
	 "Sets the story variables to 0. Used when a new game starts."},
	{"shake", "Visual", "shake(xStrength, xPeriod, yStrength, yPeriod)",
	 "Shakes the screen until shakeoff(). xStrength: Size of the horizontal shake in pixels. 0 for none. "
	 "xPeriod: Frames for one swing. yStrength: Size of the vertical shake in pixels. 0 for none. yPeriod: "
	 "Frames for one swing."},
	{"shakeoff", "Visual", "shakeoff()",
	 "Stops shake(). The current swing ends first."},

	// -- Battle --
	{"battle", "Battle", "battle(encounter, flags)",
	 "Starts a battle. encounter: Encounter ID. flags: See the list in the FF8 Modding Wiki."},
	{"battleresult", "Battle", "battleresult()",
	 "Reads how the last battle ended. Result: temp_0:."},
	{"battleon", "Battle", "battleon()",
	 "Enables random battles."},
	{"battleoff", "Battle", "battleoff()",
	 "Disables random battles. battle() still works."},
	{"battlemode", "Battle", "battlemode(flags)",
	 "Sets the flags of the random battles of the field. flags: See the list in the FF8 Modding Wiki."},
	{"battlecut", "Battle", "battlecut()",
	 "Turns off every battle: random ones and those started by battle()."},

	// -- Party / Characters --
	{"addparty", "Party", "addparty(character)",
	 "Puts a character in the first free place of the party. character: Character ID: 0 Squall, 1 Zell, 2 "
	 "Irvine, 3 Quistis, 4 Rinoa, 5 Selphie, 6 Seifer, 7 Edea, 8 Laguna, 9 Kiros, 10 Ward."},
	{"subparty", "Party", "subparty(character)",
	 "Takes a character out of the party. character: Character ID: 0 Squall, 1 Zell, 2 Irvine, 3 Quistis, "
	 "4 Rinoa, 5 Selphie, 6 Seifer, 7 Edea, 8 Laguna, 9 Kiros, 10 Ward."},
	{"setparty", "Party", "setparty(member1, member2, member3)",
	 "Chooses the three members of the party. member1: Character ID of the leader, or 255 for nobody. See "
	 "addparty() for the list. member2: Character ID, or 255. member3: Character ID, or 255."},
	{"isparty", "Party", "isparty(character)",
	 "Tests whether a character is in the party. character: Character ID: 0 Squall, 1 Zell, 2 Irvine, 3 "
	 "Quistis, 4 Rinoa, 5 Selphie, 6 Seifer, 7 Edea, 8 Laguna, 9 Kiros, 10 Ward. Result: temp_0: place in "
	 "the party (0, 1 or 2), or -1."},
	{"addmember", "Party", "addmember(character)",
	 "Makes a character available. The party of three does not change. character: Character ID: 0 Squall, "
	 "1 Zell, 2 Irvine, 3 Quistis, 4 Rinoa, 5 Selphie, 6 Seifer, 7 Edea, 8 Laguna, 9 Kiros, 10 Ward."},
	{"submember", "Party", "submember(character)",
	 "Makes a character unavailable and takes off what they have junctioned. character: Character ID: 0 "
	 "Squall, 1 Zell, 2 Irvine, 3 Quistis, 4 Rinoa, 5 Selphie, 6 Seifer, 7 Edea, 8 Laguna, 9 Kiros, 10 "
	 "Ward."},
	{"ismember", "Party", "ismember(character)",
	 "Tests whether a character is available, even if they are not in the party of three. character: "
	 "Character ID: 0 Squall, 1 Zell, 2 Irvine, 3 Quistis, 4 Rinoa, 5 Selphie, 6 Seifer, 7 Edea, 8 Laguna, "
	 "9 Kiros, 10 Ward. Result: temp_0: 0 if not available, another value if available."},
	{"getparty", "Party", "getparty(partySlot)",
	 "Reads which character is in a place of the party. partySlot: 0, 1 or 2. Result: temp_0: character "
	 "ID, or 255 if the place is empty."},
	{"join", "Party", "join()",
	 "Makes the two other party members walk to this entity, then follow the player again."},
	{"split", "Party", "split(x1, y1, z1, x2, y2, z2, x3, y3, z3)",
	 "Sends each of the three party members to a point. Used at the start of scenes. x1: Where the leader "
	 "goes. x2: Where the second member goes. x3: Where the third member goes."},
	{"junction", "Party", "junction(mode)",
	 "Starts or ends a Laguna dream. mode: 0 ends the dream, 1 starts it, 3 starts it and opens the "
	 "junction exchange menu."},
	{"setdress", "Party", "setdress(character, clothes)",
	 "Chooses the clothes a character wears in battle and in the menu. character: Character ID: 0 Squall, "
	 "1 Zell, 2 Irvine, 3 Quistis, 4 Rinoa, 5 Selphie, 6 Seifer, 7 Edea, 8 Laguna, 9 Kiros, 10 Ward. "
	 "clothes: 0 for the normal clothes, 1 for the alternative ones, such as the SeeD uniform."},
	{"getdress", "Party", "getdress(character)",
	 "Reads which clothes a character wears. character: Character ID: 0 Squall, 1 Zell, 2 Irvine, 3 "
	 "Quistis, 4 Rinoa, 5 Selphie, 6 Seifer, 7 Edea, 8 Laguna, 9 Kiros, 10 Ward. Result: temp_0: 0 normal, "
	 "1 alternative."},
	{"resetgf", "Party", "resetgf(character)",
	 "Takes off all the GF, magic and abilities a character has junctioned. character: Character ID: 0 "
	 "Squall, 1 Zell, 2 Irvine, 3 Quistis, 4 Rinoa, 5 Selphie, 6 Seifer, 7 Edea, 8 Laguna, 9 Kiros, 10 "
	 "Ward."},

	// -- Items / Magic / Cards --
	{"additem", "Items", "additem(quantity, item)",
	 "Gives items to the player. quantity: Number of items. item: Item ID."},
	{"hasitem", "Items", "hasitem(item)",
	 "Tests whether the player has an item. item: Item ID. Result: temp_0: 1 or 0."},
	{"addmagic", "Items", "addmagic(character, magic, quantity)",
	 "Gives spells to a party member. character: Character ID: 0 Squall, 1 Zell, 2 Irvine, 3 Quistis, 4 "
	 "Rinoa, 5 Selphie, 6 Seifer, 7 Edea, 8 Laguna, 9 Kiros, 10 Ward. magic: Magic ID. quantity: Number of "
	 "spells. It stops at 100 in stock."},
	{"setcard", "Items", "setcard(owner, card)",
	 "Moves a Triple Triad card to someone. owner: Owner number. 240 is the player. card: Card ID: 0 to 76 "
	 "normal, 77 to 109 rare. Result: temp_0: 0 if it worked, -1 if not."},
	{"getcard", "Items", "getcard(card)",
	 "Gives a Triple Triad card to the player. card: Card ID: 0 to 76 normal, 77 to 109 rare. Result: "
	 "temp_0: 0 if it worked, -1 if not."},
	{"howmanycard", "Items", "howmanycard(card)",
	 "Counts how many copies of a card the player has. card: Card ID: 0 to 76 normal, 77 to 109 rare. "
	 "Result: temp_0: number of copies, or -1 if the player never had the card."},
	{"wherecard", "Items", "wherecard(card)",
	 "Tells who has a rare card. card: Card ID, 77 to 109. Result: temp_0: owner number, 240 for the "
	 "player."},
	{"drawpoint", "Items", "drawpoint(drawPoint)",
	 "Runs a whole draw point: messages, choice of the character, and magic received. drawPoint: Draw "
	 "point ID, from 1. It gives the spell, see the list of draw points."},
	{"setdrawpoint", "Items", "setdrawpoint(visible)",
	 "Shows the swirl of the draw point of the field, at the position of this entity. visible: 1 always "
	 "visible, 0 only visible with the Move-Find ability."},
	{"cardgame", "Items", "cardgame(deckID, gameRules, tradeRules, rareCardChance, aiSearchProfile, aiStrategyProfile, cardLevels)",
	 "Starts a game of Triple Triad. deckID: Owner number of the opponent, see Deck ID. gameRules: See "
	 "Game rules. Usually the rules of the region, from variable 292. tradeRules: See Trade rules. Usually "
	 "the rule of the region, from variable 293. rareCardChance: 0 to 100, see Rare card chance. "
	 "aiSearchProfile: How far the opponent thinks ahead. aiStrategyProfile: What the opponent looks for. "
	 "cardLevels: See Allowed card level mask. Result: registers 0 and 1."},
	{"addgil", "Items", "addgil(gil)",
	 "Gives gil to the player, or takes some. gil: Negative to take money."},

	// -- Menus / UI --
	{"menunormal", "Menus", "menunormal()",
	 "Opens the main menu."},
	{"menuphs", "Menus", "menuphs()",
	 "Opens the PHS menu, where the player chooses the party."},
	{"menushop", "Menus", "menushop(shop)",
	 "Opens a shop. shop: See the list in the FF8 Modding Wiki."},
	{"menusave", "Menus", "menusave()",
	 "Opens the save menu."},
	{"menuname", "Menus", "menuname(name)",
	 "Opens the screen where the player chooses a name. For a GF, the party also receives it. name: See "
	 "the list in the FF8 Modding Wiki."},
	{"saveenable", "Menus", "saveenable(allowed)",
	 "Allows or forbids saving from the menu. allowed: 1 allows it, 0 forbids it."},
	{"phsenable", "Menus", "phsenable(allowed)",
	 "Allows or forbids changing the party from the menu. allowed: 1 allows it, 0 forbids it."},
	{"phspower", "Menus", "phspower(on)",
	 "Turns on or off the possibility of changing the party, everywhere in the game. on: 1 turns it on, 0 "
	 "turns it off."},
	{"menuenable", "Menus", "menuenable()",
	 "Lets the player open the menu."},
	{"menudisable", "Menus", "menudisable()",
	 "Prevents the player from opening the menu."},

	// -- Timers --
	{"settimer", "Timers", "settimer(seconds)",
	 "Sets the time left on the countdown timer. seconds: Time left."},
	{"disptimer", "Timers", "disptimer(x, y)",
	 "Shows the countdown timer and starts it. x: Left of the timer on the screen. y: Top of the timer."},
	{"gettimer", "Timers", "gettimer()",
	 "Reads the time left on the countdown timer. Result: temp_0: seconds left."},
	{"killtimer", "Timers", "killtimer()",
	 "Stops the countdown timer and hides it."},

	// -- Background Animation --
	{"bganime", "Background", "bganime(firstState, lastState)",
	 "Plays an animation of the background once, and waits for its end. firstState: State shown first, "
	 "from 0. lastState: State shown last. If it is lower than the first one, the animation plays "
	 "backwards."},
	{"rbganime", "Background", "rbganime(firstState, lastState)",
	 "Plays an animation of the background once. The script does not wait. firstState: State shown first, "
	 "from 0. lastState: State shown last. If it is lower than the first one, the animation plays "
	 "backwards."},
	{"rbganimeloop", "Background", "rbganimeloop(firstState, lastState)",
	 "Repeats an animation of the background. The script does not wait. firstState: State shown first, "
	 "from 0. lastState: State shown last. If it is lower than the first one, the animation plays "
	 "backwards."},
	{"bganimesync", "Background", "bganimesync()",
	 "Waits until the animation of this background entity ends."},
	{"bgdraw", "Background", "bgdraw(state)",
	 "Shows one state of a part of the background. state: State to show, from 0."},
	{"bgoff", "Background", "bgoff()",
	 "Stops drawing this part of the background."},
	{"bganimespeed", "Background", "bganimespeed(delay)",
	 "Sets how long each state of a background animation stays on the screen. delay: Number of frames for "
	 "each state. Higher is slower."},
	{"bgshade", "Background", "bgshade(duration, red1, green1, blue1, red2, green2, blue2)",
	 "Changes the colour of a part of the background from one to another, and waits. duration: Number of "
	 "frames. red1: Start colour. 128 is the normal colour. Lower is darker, higher is brighter. red2: End "
	 "colour."},

	// -- Salary / SeeD --
	{"saralyoff", "Salary", "saralyoff()",
	 "Stops the SeeD pay, and its messages."},
	{"saralyon", "Salary", "saralyon()",
	 "Starts the SeeD pay, and its messages."},
	{"saralydispoff", "Salary", "saralydispoff()",
	 "Hides the message shown when the SeeD pay arrives. The money is still paid."},
	{"saralydispon", "Salary", "saralydispon()",
	 "Shows the message when the SeeD pay arrives."},
	{"addseedlevel", "Salary", "addseedlevel(points)",
	 "Adds points to the SeeD rank, or removes some. points: 100 points are one rank. Negative to remove."},

	// -- Game State --
	{"gameover", "Game State", "gameover()",
	 "Ends the game and goes back to the title screen."},
	{"rnd", "Game State", "rnd()",
	 "Gives a random number. Result: temp_0: 0 to 255."},
	{"setplace", "Game State", "setplace(place)",
	 "Sets the name of the place shown in the menu and on saved games. place: Place number."},
	{"runenable", "Game State", "runenable()",
	 "Lets the player run again."},
	{"rundisable", "Game State", "rundisable()",
	 "Makes the player walk only."},
	{"hold", "Game State", "hold(character, locked, unused)",
	 "Prevents the player from moving a character in or out of the party, or allows it again. character: "
	 "Character ID: 0 Squall, 1 Zell, 2 Irvine, 3 Quistis, 4 Rinoa, 5 Selphie, 6 Seifer, 7 Edea, 8 Laguna, "
	 "9 Kiros, 10 Ward. locked: 1 locks the character, 0 unlocks them. unused: The handler ignores it."},
	{"dying", "Game State", "dying()",
	 "Gives 1 HP to the party members who have none."},
	{"setwitch", "Game State", "setwitch(unlocked)",
	 "Unlocks the Angel Wing limit break of Rinoa, or removes it. unlocked: 1 unlocks it, 0 removes it."},
	{"setodin", "Game State", "setodin()",
	 "Unlocks Odin, as if the player had beaten him."},
	{"angelodisable", "Game State", "angelodisable(disabled)",
	 "Prevents Angelo from taking part in battles, or allows it again. disabled: 1 disables Angelo, 0 "
	 "enables it."},
	{"setgeta", "Game State", "setgeta(height)",
	 "Stores a height offset for the model. No visible effect was found on PC. height: 17 by default."},

	// -- Last Dungeon --
	{"lastin", "Last Dungeon", "lastin(seal)",
	 "Starts the rules of Ultimecia's Castle: sealed functions and two parties. seal: 1 seals all the "
	 "functions, 0 keeps those already unsealed."},
	{"lastout", "Last Dungeon", "lastout()",
	 "Ends the rules of Ultimecia's Castle: all functions are available again."},
	{"sealedoff", "Last Dungeon", "sealedoff(functions)",
	 "Gives back one or more sealed functions in Ultimecia's Castle. functions: Sum of the values listed "
	 "in the FF8 Modding Wiki."},

	// -- Tutorial --
	{"tuto", "Tutorial", "tuto(tutorial)",
	 "Shows one tutorial, such as the explanation of junctions. tutorial: Tutorial number."},
	{"menututo", "Tutorial", "menututo()",
	 "Opens the Tutorial menu."},
	{"menutips", "Tutorial", "menutips(topic)",
	 "Adds a topic to the Information page of the Tutorial menu. topic: Topic number, 0 to 127."},

	// -- Misc --
	{"followon", "Misc", "followon()",
	 "This party member follows the player again."},
	{"followoff", "Misc", "followoff()",
	 "This party member no longer follows the player."},
	{"polycolor", "Misc", "polycolor(red, green, blue)",
	 "Colours the model of this entity. red: 128 is the normal colour. Lower is darker, higher is "
	 "brighter."},
	{"polycolorall", "Misc", "polycolorall(red, green, blue)",
	 "Colours the models of every entity of the field, to match its light. red: 128 is the normal colour. "
	 "Lower is darker, higher is brighter."},
	{"dcoladd", "Misc", "dcoladd(red, green, blue)",
	 "Adds a colour to the whole screen at once. red: 0 to 255."},
	{"dcolsub", "Misc", "dcolsub(red, green, blue)",
	 "Removes a colour from the whole screen at once. red: 0 to 255."},
	{"tcoladd", "Misc", "tcoladd(red, green, blue, duration)",
	 "Goes little by little from the current colour of the screen to a new one, which is added to the "
	 "picture. red: Final colour, 0 to 255. duration: Number of frames."},
	{"tcolsub", "Misc", "tcolsub(red, green, blue, duration)",
	 "Goes little by little from the current colour of the screen to a new one, which is removed from the "
	 "picture. red: Final colour, 0 to 255. duration: Number of frames."},
	{"fcoladd", "Misc", "fcoladd(red1, green1, blue1, red2, green2, blue2, duration)",
	 "Goes little by little from one colour to another, added to the picture. red1: Start colour, 0 to "
	 "255. red2: Final colour, 0 to 255. duration: Number of frames."},
	{"colsync", "Misc", "colsync()",
	 "Waits until the colour change of the screen ends."},
	{"inittrace", "Misc", "inittrace()",
	 "Forgets the path the two followers walk on, and starts it again from where the player is."},
	{"copyinfo", "Misc", "copyinfo(entity)",
	 "Moves this entity to the place of another one, with the same direction and speed. entity: ID of the "
	 "entity to copy, pushed with pshac()."},
	{"openeyes", "Misc", "openeyes()",
	 "Keeps the eyes of the model open. They no longer blink."},
	{"closeeyes", "Misc", "closeeyes()",
	 "Closes the eyes of the model."},
	{"blinkeyes", "Misc", "blinkeyes(blinking)",
	 "Makes the eyes of the model blink again, after openeyes() or closeeyes(). blinking: Setting of the "
	 "blinking. 128 by default."},
	{"swap", "Misc", "swap()",
	 "Exchanges the party with the second one, in Ultimecia's Castle."},

	// -- Footstep Control --
	{"footstepon", "Footsteps", "footstepon()",
	 "Turns on the footstep sounds of the entity."},
	{"footstepoff", "Footsteps", "footstepoff()",
	 "Turns off the footstep sounds of the entity."},
	{"footstepoffall", "Footsteps", "footstepoffall()",
	 "Turns off the footstep sounds of every entity."},
	{"footstepcut", "Footsteps", "footstepcut()",
	 "Goes back to the default footstep sounds, after footstep()."},
	{"footstepcopy", "Footsteps", "footstepcopy()",
	 "Gives the footstep sounds of this entity (footstep()) to every entity."},

	// -- Animation State --
	{"pushanime", "Animation", "pushanime()",
	 "Remembers the current animation of the entity, with its frame, speed and mode."},
	{"popanime", "Animation", "popanime()",
	 "Goes back to the animation saved by pushanime()."},

	// -- Particles --
	{"particleon", "Visual", "particleon(emitter)",
	 "Starts a particle emitter of the field: smoke, rain, sparks... emitter: Emitter of the .pmd file of "
	 "the field, 0 to 15."},
	{"particleoff", "Visual", "particleoff(emitter)",
	 "Stops a particle emitter of the field. emitter: Emitter of the .pmd file of the field, 0 to 15."},
	{"particleset", "Visual", "particleset(emitter)",
	 "Starts a particle emitter that follows this entity. emitter: Emitter of the .pmd file of the field, "
	 "0 to 15."},

	// -- Additional Visual --
	{"ending", "Visual", "ending()",
	 "Does nothing on PC and never continues."},
	{"shadeform", "Visual", "shadeform(radius1, radius2, radius3, radius4, radius5, radius6, radius7, radius8)",
	 "Sets the shape of the shadow under the entity, with one radius for each of eight directions. "
	 "radius1: Radius in world units, towards -Y. radius2: Towards -X -Y. radius3: Towards -X. radius4: "
	 "Towards -X +Y. radius5: Towards +Y. radius6: Towards +X +Y. radius7: Towards +X. radius8: Towards +X "
	 "-Y."},
	{"shadeset", "Visual", "shadeset(size)",
	 "Sets the size of the round shadow under the entity. size: Radius of the shadow in world units. 48 by "
	 "default."},
	{"fadenone", "Visual", "fadenone()",
	 "Shows the picture at once and removes any fade or colour."},
	{"mapfadeoff", "Visual", "mapfadeoff()",
	 "The screen does not fade to black the next time the player leaves the field."},
	{"mapfadeon", "Visual", "mapfadeon()",
	 "The screen fades to black when the player leaves the field. This is the normal behaviour."},
	{"stopvibrate", "Visual", "stopvibrate()",
	 "Does nothing on PC."},

	// -- Additional Music/Sound --
	{"crossmusic", "Music", "crossmusic(volume, duration)",
	 "Plays the music loaded by musicload() instead of the current one, at a given volume. volume: 0 to "
	 "127. duration: Length of the crossfade. Ignored on PC."},
	{"dualmusic", "Music", "dualmusic(volume)",
	 "Plays the music loaded by musicload() on top of the current one. volume: 0 to 127."},
	{"musicvolfade", "Music", "musicvolfade(channel, duration, startVolume, endVolume)",
	 "Sets the volume of a music, then changes it little by little. channel: 0 for the main music, 1 for "
	 "the second one (dualmusic()). duration: Number of frames. startVolume: 0 to 127. endVolume: 0 to "
	 "127."},
	{"musicstatus", "Music", "musicstatus()",
	 "Tests whether a music is playing. Result: temp_0: 0 if no music is playing, another value if one is."},
	{"musicreplay", "Music", "musicreplay()",
	 "Plays the last music of the field again, from the start."},
	{"musicskip", "Music", "musicskip(position)",
	 "Plays the music loaded by musicload() from a given place, to continue a music in the next field. "
	 "position: Place in the music, as given by getmusicpos()."},
	{"musicvolsync", "Music", "musicvolsync()",
	 "Does not wait on PC. It was meant to wait for the end of musicvoltrans()."},
	{"choicemusic", "Music", "choicemusic(instruments, unused)",
	 "Plays the concert of Fisherman's Horizon, with the chosen instruments. instruments: One bit for each "
	 "part of the music. Variable 360 holds the value made from the four choices of the player. unused: "
	 "The handler ignores it."},
	{"initsound", "Music", "initsound()",
	 "Stops every sound effect and puts all volumes and pans back to normal."},
	{"loadsync", "Music", "loadsync()",
	 "Does nothing on PC."},

	// -- Additional Party --
	{"changeparty", "Party", "changeparty(partySlot, character)",
	 "Puts a character in a given place of the party, instead of whoever is there. partySlot: 0, 1 or 2. "
	 "character: Character ID: 0 Squall, 1 Zell, 2 Irvine, 3 Quistis, 4 Rinoa, 5 Selphie, 6 Seifer, 7 "
	 "Edea, 8 Laguna, 9 Kiros, 10 Ward."},
	{"refreshparty", "Party", "refreshparty()",
	 "Finds the entities of the current party members again."},
	{"setparty2", "Party", "setparty2()",
	 "Puts the characters who are not in the party in the second party, used by swap()."},

	// -- Additional Background --
	{"bganimeflag", "Background", "bganimeflag(flags)",
	 "Does nothing on PC. flags: Stored in the background entity, never read."},
	{"bgshadestop", "Background", "bgshadestop()",
	 "Stops the colour change of this background entity."},
	{"rbgshadeloop", "Background", "rbgshadeloop(duration1To2, duration2To1, red1, green1, blue1, red2, green2, blue2, pauseOn2, pauseOn1)",
	 "Makes a part of the background go back and forth between two colours. Used for lights. duration1To2: "
	 "Frames to go from colour 1 to colour 2. duration2To1: Frames to come back. red1: First colour. 128 "
	 "is the normal colour. Lower is darker, higher is brighter. red2: Second colour. pauseOn2: Frames to "
	 "stay on colour 2. pauseOn1: Frames to stay on colour 1."},
	{"bgshadeoff", "Background", "bgshadeoff()",
	 "Stops the colour change of this background entity and sets its colours to 0."},
	{"bgclear", "Background", "bgclear(clear)",
	 "Clears the screen before each frame is drawn. clear: 1 clears the screen, 0 does not (default)."},

	// -- Additional Entity --
	{"mesforcus", "Entity", "mesforcus(window)",
	 "Chooses which open window reacts to the buttons. window: Message window, 0 to 7."},
	{"shadetimer", "Entity", "shadetimer(shade)",
	 "Sets the shade of the digits of the countdown timer. shade: Shade of the digits."},
	{"setroottrans", "Entity", "setroottrans(offset)",
	 "Shifts the root of the model along its vertical axis, under its animations. offset: Added to the "
	 "position of the root bone. 0 by default."},
	{"pcopyinfo", "Entity", "pcopyinfo(partySlot)",
	 "Moves this entity to the place of a party member, with the same direction and speed. partySlot: 0, 1 "
	 "or 2."},
	{"axis", "Entity", "axis(angle, duration)",
	 "Changes which way the player walks for each direction of the D-pad. angle: 256 for a full turn. The "
	 "normal value is in the .inf file. duration: Frames to go from the current angle to the new one."},
	{"axissync", "Entity", "axissync()",
	 "Waits until axis() has finished."},

	// -- Lines/Triggers --
	{"doorlineoff", "Lines", "doorlineoff()",
	 "The door no longer opens when the player comes close."},
	{"doorlineon", "Lines", "doorlineon()",
	 "The door opens when the player comes close. Doors are on by default."},

	// -- UI Bars --
	{"setbar", "Menus", "setbar(gauge, value)",
	 "Changes the value shown by a gauge. gauge: 0 or 1. value: New value."},
	{"dispbar", "Menus", "dispbar(gauge, x, y, style, minimum, maximum, value)",
	 "Shows a gauge, for example the health of the two fighters in Balamb Garden. gauge: 0 or 1. x: Left "
	 "of the gauge on the screen. y: Top of the gauge. style: Drawing options. 2 shows changes at once "
	 "instead of moving the gauge little by little. minimum: Value of an empty gauge. maximum: Value of a "
	 "full gauge. value: Value at the start."},
	{"killbar", "Menus", "killbar(gauge)",
	 "Removes a gauge from the screen. gauge: 0 or 1."},

	// -- Player Input --
	{"key", "Player Control", "key(control)",
	 "Gives or takes away the control of the player's character. control: 0 takes the control away, "
	 "another value gives it back."},
	{"keysighnchange", "Player Control", "keysighnchange(key)",
	 "Does nothing on PC. key: Ignored."},

	// -- Additional Game State --
	{"sethp", "Game State", "sethp(character, hp)",
	 "Sets the HP of a character. character: Character ID, 0 to 7. See addparty() for the list. hp: New "
	 "HP."},
	{"gethp", "Game State", "gethp(character)",
	 "Reads the HP of a character. character: Character ID, 0 to 7. See addparty() for the list. Result: "
	 "temp_0: current HP."},
	{"rest", "Game State", "rest()",
	 "Heals the HP and status of the whole group, as a night at the hotel does."},
	{"addpastgil", "Game State", "addpastgil(gil)",
	 "Gives gil to Laguna's party, or takes some. Their money is separate. gil: Negative to take money."},
	{"broken", "Game State", "broken(gauge, x, y, style, minimum, maximum, value, width)",
	 "Shows a gauge, like dispbar(), with a chosen width. gauge: 0 or 1. x: Left of the gauge on the "
	 "screen. y: Top of the gauge. style: Drawing options. 2 shows changes at once instead of moving the "
	 "gauge little by little. minimum: Value of an empty gauge. maximum: Value of a full gauge. value: "
	 "Value at the start. width: Width of the gauge in pixels."},

	// -- Map Transitions --
	{"premapjump2", "Map Transitions", "premapjump2(field)",
	 "Does nothing on PC. field: Field ID, ignored on PC."},

	// -- Opcodes without a name in the executable, named after the other ones --
	{"lookdown", "Positioning", "lookdown(side)",
	 "Makes the entity look down, in 30 frames. side: 0 straight, 1 to the right, 2 to the left."},
	{"lookup", "Positioning", "lookup(side)",
	 "Makes the entity look up, in 30 frames. side: 0 straight, 1 to the right, 2 to the left."},
	{"dirlock", "Movement", "dirlock(keep)",
	 "Chooses whether the entity turns towards where it goes. keep: 1 keeps the current facing, 0 turns "
	 "towards the target."},
	{"clockwiseturn", "Turning", "clockwiseturn(angle, duration)",
	 "Turns the entity clockwise to an angle, at constant speed. angle: 256 is a full turn. 0 faces -Y, 64 "
	 "+X, 128 +Y and 192 -X. duration: Length of the turn in frames."},
	{"counterclockwiseturn", "Turning", "counterclockwiseturn(angle, duration)",
	 "Turns the entity counterclockwise to an angle, at constant speed. angle: 256 is a full turn. 0 faces "
	 "-Y, 64 +X, 128 +Y and 192 -X. duration: Length of the turn in frames."},
	{"clockwiseturn2", "Turning", "clockwiseturn2(angle, duration)",
	 "Turns the entity clockwise to an angle, starting and ending slowly. angle: 256 is a full turn. 0 "
	 "faces -Y, 64 +X, 128 +Y and 192 -X. duration: Length of the turn in frames."},
	{"counterclockwiseturn2", "Turning", "counterclockwiseturn2(angle, duration)",
	 "Turns the entity counterclockwise to an angle, starting and ending slowly. angle: 256 is a full "
	 "turn. 0 faces -Y, 64 +X, 128 +Y and 192 -X. duration: Length of the turn in frames."},
	{"getmusicpos", "Music", "getmusicpos()",
	 "Gives the current place in the music. On PC the result is always 0. Result: registers 0 and 1: "
	 "always 0 on PC."},
	{"rpcturn", "Turning", "rpcturn(partySlot, duration)",
	 "Turns the entity towards a party member, starting and ending slowly. The script does not wait. "
	 "partySlot: 0, 1 or 2. duration: Length of the turn in frames."},
	{"turnsync", "Turning", "turnsync()",
	 "Waits until the entity has finished turning."},
	{"sestatus", "Sound", "sestatus(channel)",
	 "Was meant to test whether a sound effect is playing. On PC the result is always 0. channel: Sound "
	 "channel, ignored on PC. Result: temp_0: always 0 on PC."},
	{"preservesoundchannel", "Sound", "preservesoundchannel(channel)",
	 "Keeps a sound effect playing when the next field loads. channel: Channel mask, one bit for each "
	 "channel. sestop() and the volume opcodes use the same value."},
	{"ladderspeed", "Movement", "ladderspeed(speed)",
	 "Sets how fast entities climb ladders. speed: 28 by default. 4 is 1 world unit per frame, so 28 is 7."},
	{"setdrawpointid", "Items", "setdrawpointid(drawPoint)",
	 "Tells which draw point is in this field, so that the swirl shows its state. drawPoint: Draw point "
	 "ID, from 1. Same value as for drawpoint()."},

	{nullptr, nullptr, nullptr, nullptr}
};

JsmHelpDialog::JsmHelpDialog(QWidget *parent)
    : QDialog(parent)
{
	setWindowTitle(tr("Script Reference"));
	resize(800, 600);

	_searchField = new QLineEdit(this);
	_searchField->setPlaceholderText(tr("Search opcodes..."));

	_categoryTree = new QTreeWidget(this);
	_categoryTree->setHeaderHidden(true);
	_categoryTree->setMaximumWidth(220);
	_categoryTree->setMinimumWidth(160);

	_detailView = new QTextBrowser(this);
	_detailView->setOpenExternalLinks(true);

	QHBoxLayout *mainLayout = new QHBoxLayout();
	QVBoxLayout *leftLayout = new QVBoxLayout();
	leftLayout->addWidget(_searchField);
	leftLayout->addWidget(_categoryTree);
	mainLayout->addLayout(leftLayout);
	mainLayout->addWidget(_detailView, 1);

	QVBoxLayout *outerLayout = new QVBoxLayout(this);
	outerLayout->addLayout(mainLayout);

	QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Close, this);
	outerLayout->addWidget(buttonBox);

	connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
	connect(_categoryTree, &QTreeWidget::itemSelectionChanged, this, &JsmHelpDialog::onCategorySelected);
	connect(_categoryTree, &QTreeWidget::itemDoubleClicked, this, &JsmHelpDialog::onItemDoubleClicked);
	connect(_searchField, &QLineEdit::textChanged, this, &JsmHelpDialog::onSearch);

	buildContent();
}

void JsmHelpDialog::buildContent()
{
	QMap<QString, QTreeWidgetItem *> categories;

	for (int i = 0; opcodeHelpData[i].name != nullptr; ++i) {
		const OpcodeHelp &h = opcodeHelpData[i];
		QString cat = QString::fromLatin1(h.category);

		if (!categories.contains(cat)) {
			QTreeWidgetItem *catItem = new QTreeWidgetItem(QStringList() << cat);
			catItem->setData(0, Qt::UserRole, -1);
			QFont f = catItem->font(0);
			f.setBold(true);
			catItem->setFont(0, f);
			_categoryTree->addTopLevelItem(catItem);
			categories[cat] = catItem;
		}

		QTreeWidgetItem *item = new QTreeWidgetItem(QStringList() << QString::fromLatin1(h.name));
		item->setData(0, Qt::UserRole, i);
		categories[cat]->addChild(item);
	}

	_categoryTree->expandAll();

	_detailView->setHtml(
	    "<h2>FF8 Field Script Reference</h2>"
	    "<p>Select an opcode from the list to see its documentation.</p>"
	    "<p>The code language supports:</p>"
	    "<ul>"
	    "<li><b>Control flow:</b> if/else/end, while/end, wait while, forever, repeat/until</li>"
	    "<li><b>Assignments:</b> var = expr, var += expr, etc.</li>"
	    "<li><b>Function calls:</b> opcodeNames(arg1, arg2, ...)</li>"
	    "<li><b>Expressions:</b> arithmetic (+, -, *, /, %), comparison (==, !=, &gt;, &lt;), "
	    "bitwise (&amp;, |, ^, ~, &gt;&gt;, &lt;&lt;), logical (and, or, !)</li>"
	    "<li><b>Variables:</b> N_ubyte, N_uword, N_ulong, N_sbyte, N_sword, N_slong, temp_N, model_N</li>"
	    "<li><b>Constants:</b> text_N, map_N, item_N, magic_N, character names, key names</li>"
	    "</ul>"
	    "<p>Source: <a href='https://hobbitdur.github.io/FF8ModdingWiki/technical-reference/field/field-opcodes/'>"
	    "FF8 Modding Wiki</a></p>"
	);
}

void JsmHelpDialog::onCategorySelected()
{
	QList<QTreeWidgetItem *> items = _categoryTree->selectedItems();
	if (items.isEmpty()) return;

	int idx = items.first()->data(0, Qt::UserRole).toInt();
	if (idx < 0) {
		QTreeWidgetItem *catItem = items.first();
		QString html = QString("<h2>%1</h2>").arg(catItem->text(0).toHtmlEscaped());
		for (int c = 0; c < catItem->childCount(); ++c) {
			int childIdx = catItem->child(c)->data(0, Qt::UserRole).toInt();
			if (childIdx >= 0) {
				const OpcodeHelp &h = opcodeHelpData[childIdx];
				html += QString("<h3>%1</h3><pre>%2</pre><p>%3</p><hr>")
				        .arg(QString::fromLatin1(h.name).toHtmlEscaped(),
				             QString::fromLatin1(h.signature).toHtmlEscaped(),
				             QString::fromLatin1(h.description).toHtmlEscaped());
			}
		}
		_detailView->setHtml(html);
		return;
	}

	const OpcodeHelp &h = opcodeHelpData[idx];
	_detailView->setHtml(
	    QString("<h2>%1</h2>"
	            "<p><b>Category:</b> %2</p>"
	            "<h3>Signature</h3><pre>%3</pre>"
	            "<h3>Description</h3><p>%4</p>")
	    .arg(QString::fromLatin1(h.name).toHtmlEscaped(),
	         QString::fromLatin1(h.category).toHtmlEscaped(),
	         QString::fromLatin1(h.signature).toHtmlEscaped(),
	         QString::fromLatin1(h.description).toHtmlEscaped())
	);
}

void JsmHelpDialog::onSearch(const QString &text)
{
	QString lower = text.toLower();
	for (int i = 0; i < _categoryTree->topLevelItemCount(); ++i) {
		QTreeWidgetItem *cat = _categoryTree->topLevelItem(i);
		bool anyVisible = false;
		for (int c = 0; c < cat->childCount(); ++c) {
			QTreeWidgetItem *child = cat->child(c);
			bool match = lower.isEmpty() || child->text(0).toLower().contains(lower);
			child->setHidden(!match);
			if (match) anyVisible = true;
		}
		cat->setHidden(!anyVisible && !lower.isEmpty());
		if (anyVisible) cat->setExpanded(true);
	}
}

void JsmHelpDialog::onItemDoubleClicked(QTreeWidgetItem *item, int column)
{
	Q_UNUSED(column)
	int idx = item->data(0, Qt::UserRole).toInt();
	if (idx < 0) return; // Category header, ignore

	QString sig = QString::fromLatin1(opcodeHelpData[idx].signature);
	emit insertSignature(sig);
}
