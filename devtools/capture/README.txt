Pictures of the city and what they cost, without starting the game: no window, no sound, no input, no saved game.
This folder is a tool of the workshop and is never merged into the game.

  bash <agents>/gfx-speed/devtools/capture/capture.sh <worktree> [switches]

builds the tool with the gridlock.cpp of that worktree (about a minute and a half the first time and after a change of the C++ code), then takes the pictures of
shots.txt. PNG files, times.csv and log.txt go to <agents>/shots/<name of the worktree>.

  -k a,b,c     only these places; a name that ends in * takes all that begin so
  -a "line"    one more place, written like a line of shots.txt; may be given several times; alone it takes only these
  -s FILE      another list of places
  -o DIR       another folder for the pictures
  -g FILE      shader texts from this gridlock.cpp instead of the built one: a change of a shader is seen in seconds, nothing is compiled
  -p           time, triangles and calls of every pass (passes.csv)
  -z 1688x950  size of the pictures
  -n           do not build, take the tool as it is
  -b           build only
  -O 3         optimise as the released game does (default 2)
  -t SEC       time limit, at most 90

  python -I compare.py <folder before> <folder after>       table of differences, sheets with before, after and difference

It holds agents/.lock while it builds and runs, stops at once when gridlock.exe or test.exe runs, after 90 seconds or above 1.5 GB of memory in use.
Exit code 3: a game was running. 4: stopped by a limit. Pictures already taken stay.

A place is one line: a name, then numbers in this order, then words with values. Everything has a default.
  name  x y z  yaw pitch  fov hour rain      ~y counts from the ground. yaw 0 looks east (+x), 90 downtown (+z), 180 west, -90 uptown
  eye=x,y,z at=x,y,z                         the same said with two points
  fov= hour= rain= wet= fog=                 degrees, 0..24, 0..1; wet is 1 when it rains unless it is given
  live=4                                     seconds the city lives before the picture
  static=1                                   no people, no vehicles     level=.4  how much traffic
  foot=x,z,yaw  board=x,z,yaw  car=kind,x,z,yaw     the player and the camera of the game. speed= at the start, run= seconds with UP held, cam= camera mode
  near=person  near=car  dist=2.3            looks round and goes close to somebody or some car
  put=people,number,x,z,yaw,gap,speed        a row of passers-by, always the same ones
  put=car,kind,colour,x,z,yaw,flags          a car; colour as c02020 or -, flags head+brake+left+right+reverse+siren+taxi+fire+bent+burnt
  fx=what,x,y,z,power times=.1,.4,1,3        boom sparks shards splash flash (once), smoke steam fire tyre dirt exhaust (all the time); a picture at each time
  nudge=.02                                  a second picture 2 cm further on (name_2.png) and the share of points that change: flicker
  size=1688x950 frames=60 hud=1 lite=1
  to=x,y,z secs=8                            a flight at 60 pictures a second with the city loading as in play: middle, 95 %, 99 % and worst times
Kinds: cab sedan compact sport muscle suv limo police van truck bus sportbike chopper scooter bmx

times.csv: gpu, gpu90 (middle and 90 % of 60 pictures, ms), mhz (clock of the graphics card meanwhile: compare times only at the same clock, compare.py
does), cpu (processor time of drawing), tick (one step of the city; there are two per picture), triangles and calls of all passes, seen (triangles of
the main picture), people, cars, flicker, parts (processor time by part).
The card waits for every picture here, so the processor times are those of the game's own work, not of waiting.
Middle values wander by about 0.1 ms from run to run.
