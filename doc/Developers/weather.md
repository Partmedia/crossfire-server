# Weather {#system_weather}

Weather is implemented as a built-in server module, `weather`, in
`server/modules/cfweather.cpp`.  It is disabled by default.

Note: older versions of this file said weather had been removed and kept
this document for historical purposes only.  That is no longer the case;
the sections below describe the current module.



$Id$
Guide to basic crossfire weather system:

1) As a DM, how do I turn on the weather?

Weather is controlled in three places: a command line switch, the
wsettings file, and the worldmap* values in the main settings file.

a) Enable the module.

The weather module is off by default.  Start the server with:

    crossfire-server -enable-module weather

You can confirm the state of all built-in modules with:

    crossfire-server -list-modules

There is no settings file option for this; it must be given on the
command line (or in whatever script launches your server).

b) Set dynamiclevel in wsettings.

The weather settings live in their own file, wsettings, in the server
config directory (lib/config/wsettings in the source tree).  Keeping them
separate means a disabled weather module adds little or no overhead.  The
file contains:

    worldmaptilesizex 50
    worldmaptilesizey 50
    dynamiclevel 2

worldmaptilesizex and worldmaptilesizey must match the dimensions of a
single world map tile, or undefined behavior occurs.  If wsettings is
missing, the module logs a warning and uses its built-in defaults
(50, 50, dynamiclevel 1).

Dynamiclevel:

0) No weather.  The module logs that weather is not being loaded and
does nothing else.
1) Weather is computed, but there are no visual cues on the map.
2) Weather creates visual effects on the map, like puddles, rain, snow,
etc.
3) Weather also grows items on the map, like herbs, flowers, mushrooms,
and crops.
4) Rivers and lakes will appear as a product of rainfall, snowmelt.
(NOT IMPLEMENTED: there is currently no code for this level, so it
behaves the same as level 3.)
5) The map will be entirely dynamic.  Trees and deserts will appear
depending on the weather conditions in those areas.

c) Check the worldmap values in settings.

The main settings file must define the world map layout.  The defaults
are for the standard big worldmap:

    worldmapstartx 100
    worldmapstarty 100
    worldmaptilesx 30
    worldmaptilesy 30

If any of these values (or the tile sizes in wsettings) is less than 1,
the module silently skips initialization.

d) Make sure the weather data files are installed.

The module reads these files from the config directory.  They are
installed with the rest of lib/config:

    treedefs      tree density of wooded tiles (affects humidity)
    waterdefs     water density of water tiles
    wavoiddefs    archetypes that block adding weather effects to a space
    gavoiddefs    archetypes that block adding growth to a space
    wreplacedefs  weather replacement effects (e.g. snow over grass)
    wevapdefs     replacements used when puddles evaporate
    wmeltdefs     replacements used when snow melts

When you first start the weather system, it will generate the basic
maps for the weather.  These maps are located in your var (localdir)
directory: humidmap, elevmap, watermap, treemap, pressuremap, winddirmap,
windspeedmap, gulfstreammap, temperaturemap and rainfallmap.  The current
processing position is stored in wmapcurpos.

The humidity, elevation, water and forestry maps are generated together
in one pass, and only when humidmap is missing.  The initial generation
can take a long time.  You will only have to suffer through this once,
unless you delete humidmap.  If you change treedefs or waterdefs, delete
humidmap and restart the server to regenerate them.  If you feel some
part of the weather has gone out of control, you can delete the maps at
any time, and they will be regenerated at startup.

On the first launch with weather enabled, none of these files exist yet,
so the server log will show a series of [EE] errors, each followed by an
[II] line saying that map is being initialized.  For example:

    [II] Initializing modules, stage 1
    [EE] Cannot open .../var/crossfire/pressuremap for reading
    [II] Initializing pressure maps...
    [EE] Cannot open .../var/crossfire/winddirmap for reading: No such file or directory
    [II] Initializing wind direction and speed maps...
    [EE] Cannot open .../var/crossfire/gulfstreammap for reading: No such file or directory
    [II] Initializing gulf stream maps...
    [EE] Cannot open .../var/crossfire/humidmap for reading: No such file or directory
    [II] Initializing humidity and elevation maps...
    [EE] Cannot open .../var/crossfire/temperaturemap for reading: No such file or directory
    [II] Initializing temperature map.
    [EE] Cannot open .../var/crossfire/rainfallmap for reading: No such file or directory
    [II] Initializing rainfall map...
    [EE] Can't open .../var/crossfire/wmapcurpos: No such file or directory.

This is expected, and no action is needed.  Each weather map is read from
the var directory if present, and generated from scratch if not; the
missing file is logged at error level even though it is normal on a
first run.  Notes:

- There is a pause after "Initializing humidity and elevation maps..."
  while the server reads the world map tiles.  This is the slow step;
  let it finish.
- The wmapcurpos line has no matching "Initializing" line.  When it is
  missing, the weather starts processing from the first world map tile,
  and the file is written after the first tile is processed (one game
  hour later).

To confirm everything was written, restart the server after it has run
for a while.  None of the "Cannot open ... for reading" lines should
appear on the second launch, and the map files should be present in the
var directory.  Errors that do need attention:

- "Cannot open ... for writing": the server cannot write to the var
  directory.  Check the ownership and permissions for the user that runs
  the server.
- "... data is corrupted and cannot be loaded": a map file is damaged.
  Delete it (and humidmap, if it is one of the humidity, elevation,
  water or forestry maps) and restart to regenerate it.
- The same "Cannot open ... for reading" errors on every launch: the
  maps are not being saved; see the write error above.

As the game runs, it will slowly process the worldmap, adding weather.
For a newly started server, this can lead to blockiness in the weather.
It is advised that you set the fastclock setting to 1, and run the game
for an hour or two (without players), to let the weather smooth out.  As
it runs, it will deposit overlay maps of the world in var/maps/world.
When there is one overlay per world map tile (900 with the default 30x30
layout), it has made one pass.  It's not advised to run the game in
fastclock mode normally.

Players can use the weather command to see the conditions where they
stand on the world map.  A DM using the same command gets the raw
weathermap values (temperature, humidity, pressure, wind, etc.).

If you want to see the weather visually, the server periodically writes
weather.ppm to your var directory.  The utils/test_weather program
(built with the server) can also simulate a number of ticks and write a
numbered ppm for each one.


2) How does the weather work?

There are two types of things in the weather system.  Computed values,
and random values.

Pressure is the only random value.

The world is divided into a 100x100 grid of "weathermap squares" (WM).  Each
square is computed every game hour.

The game computes humidity by looking at the amount of water in the
current WM.  It then compares the pressure of nearby squares, to compute
wind direction and speed.  Humidity is pushed to nearby squares, via the
wind.  The temperature is mostly static, but is computed by the distance
from the poles (NW and SE corners of the map) and the current season.  In
addition, the elevation of the area is taken into effect, as is
windspeed.  The equator moves up and down the map, as the seasons change,
to simulate a reverse season for north and south hemispheres.

Once the game has all of these values, it compares them against
each other, and computes the sky conditions for the current WM.  After
computing the sky conditions, the game then performs the actual changes
(if any) to the maps.

Changes to the map occur under two conditions:  1)  The map was entered
by a player.   2) The game loads and saves 1 tile per game hour, slowly
moving across the world.

3) I want to make a special snow to cover "some arch".

Snow and other weather replacements are now defined in config files
rather than in the code.  Add a line to wreplacedefs naming the arch (or
object) to find and the snow arch to place over it.  Also, add your
snow arch to wavoiddefs (with the weather effect flag set to 1), to
allow it to melt, and to avoid the game double-stacking the snow on
your square.  If your snow needs special melting behavior, add it to
wmeltdefs; otherwise melting snow becomes rain5_weather.

The tables for growing herbs and changing terrain (weather_grow and
weather_tile) are still hardcoded near the top of
server/modules/cfweather.cpp.

4) Can we make spells to affect weather?

Yes.  But remember that the game is constantly recalculating the
weather.  If you want something that will affect an area of the world for
a long period of time, you will need to modify the weather code to
special case that.  Temperature, for example, is constantly recalculated,
your spell will only work for 1 game hour.

That being said.. some amount of player fiddling can be done without
special code.  For example, if you were to crank the pressure of a WM
square up really high, and put the humidity of that square at 100%, over
a few game hours, that square would essentially become the eye of a
storm, as the wind would pick up moving outwards from it, spreading the
humidity.  Eventually, the game will flatten it out on its own, but
there will be a lingering effect for many hours to come.  Feel free to
experiment with such things.

Things that are recalculated:
temperature
sky conditions

Things that are smoothed/spread:
humidity
pressure
wind

I advise that you do not mess with the elevation or water maps, as those
are not recalculated over time.  If you change the water % of a WM
square, and don't put it back, it will stay that way until the DM deletes
the humidmap and regenerates.

5) I configured with --with-weather, but there is no weather on my
server.  Is there a build option?

configure.ac has no `--with-weather` option (nor `--with-rhg` or
`--with-check`; tests are controlled by `--disable-check`).  Autoconf
ignores unknown options and only prints a warning at the end, so that
flag does nothing.  You don't need a build flag: the weather module
(`server/modules/cfweather.cpp`) is always compiled in but disabled by
default.  Enable it at run time with
`crossfire-server -enable-module weather`, and set `dynamiclevel` to 2 or
higher in `wsettings` to see effects on the map.  `server/weather.cpp` is
a separate file that only handles day/night darkness.
