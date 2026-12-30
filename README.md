# larp-rydeme

Rides for the people of Leonida, as an app on the in-game phone.

## Install

You need larp or vodka with [ViceHook](https://github.com/0x000NULL/vicehook) 0.37 or newer, and the game build Xbox Series 1.0.2.1. On another build the app stays off and says so in `LarpRydeMe.log`.

1. Build it with `./build.sh` (needs mingw-w64 and Python 3), or run the **build** workflow on the Actions page and download `LarpRydeMe` from the finished run.
2. Copy `build/LarpRydeMe.asi` to the `mods` folder beside the game's executable.
3. Start the game. The game reads its home screen once, so a running game shows the app only after a restart.

No game file is changed. To remove the app, delete the files that start with `LarpRydeMe`.

## A shift

RydeMe is the game's own ride company. Its app for passengers stays as it is; this one is for the drivers. Open the phone, pick **RydeMe Driver** and choose **Go online**.

- **Standard** is open to everyone. **Premium** pays 70% more and tips better. It unlocks after five trips with a rating of 4.60 or more.
- Drive or wait anywhere in town. The map in the app shows the busy areas, the restaurants people leave at this hour, and **Directions to busy area** leads you to the nearest one. Within 220 meters of it the wait is half as long.
- A request shows the way on real roads from you to the passenger and on to where they want to go, with its miles, the passenger's rating and the fare. It runs out after 40 seconds. You can put the phone away while you wait: a new request arrives like a text message and plays the RydeMe chime. Take the phone out and it opens at the request.
- A ride leads you like a mission: a marker, a route on the map and a line that says what to do next.
- Passengers wait on the pavement or at the door of a home, a shop or an office. Stop near them in a car with a free seat, and they walk over and get in, in the back if the car has a back door. At the end stop near the destination and they get out.
- The places come from the whole map, about eleven thousand of them, and the app keeps away from the corners of your last 30 rides.
- Passengers write to you now and then, above all when you run late. **Message** has the answers, and a call. In the car they greet you, thank you and complain with the game's own voices.
- Now and then nobody comes. After 35 seconds at the pickup you may leave with a fee of $5. If you are far too late yourself, the passenger takes another ride.
- Crashes, speeding, the police and long detours cost comfort and stars, and get honest reviews. A passenger who has had enough wants to get out at once, and pays only a part of the fare.
- **Help** is on every page of a ride. **Take a break after this ride** pauses your shift once the ride is paid.
- Mornings, late afternoons and nights are busy: requests come faster and carry a surge. The app reminds you when the rush begins if you ask it to on the pause page or after a shift.
- Some passengers add a tip after the ride. **Earnings** has your last seven working days with their trips and active time.
- Your pay collects in the app. **Go offline** sends it to your bank account for free, **Cash out** sends it at once for $1.99, once a day.

The app keeps your last 100 ratings, your acceptance and completion rates, and gives you a level from them, from Silver to Diamond. A level brings you the better of two requests more often. The record is one for all saves.

## Settings

Put a `LarpRydeMe.ini` beside the plugin. Every key is optional; these are the defaults:

```ini
[requests]
wait_between_requests = 1.0 ; 0.5 is twice as many requests
chime_volume = 0.6          ; 0 is silent. LarpRydeMe.wav is the chime: put your own sound in its place

[pay]
into_bank = 1               ; 0 pays cash. Before the story opens your bank account you get cash either way

[world]
guide = 1                   ; the route on the map and the line that says what to do next
passengers = 1              ; people wait, get in and get out. 0 starts and ends every trip on the phone
```

## How it works

`pages/` describes the app's pages in Python, in the colors, styles and pictures of the game's own RydeMe app. The build turns them into the game's own layout format, so the game draws them with its own fonts and controls. The plugin hands them over when the game reads its layouts and adds the app's links to the launcher and the home screen on the way.

`src/rules/` holds the rules of the job and `src/view.h` the words of each page. `src/road_book.h` and `src/road_map.h` decide which roads the map needs and draw them with dots. None of them knows about the game, so `./test.sh` tests them without it. `tools/preview.sh` draws every page to `build/preview.png`; `RYDEME_PICTURES` names a folder with the game's pictures, which are not in this repository.

The app takes the place of two unused cards of the game's own RydeMe app. It works beside other ViceHook plugins, but ViceHook lets four plugins listen to the phone at once. With a fifth, the last one to start goes without.

This is a fan project and has nothing to do with any ride company or with the makers of the game.

### Where people wait

The mod doesn't search for places while you play. `src/rules/pavements.inc`, `addresses.inc` and `venues.inc` say where a person stands, where the car stops and, for pavements and doors, which way the person looks. `tools/places/find_places.cpp` makes them from the ground people of the game walk on and the things that stand on it, and `tools/places/simulate.cpp` tries out every place without the game. To make them anew, with `vicerpf` from ViceHook:

```
vicerpf map build <game>
vicerpf map export <game> --names <list of model names> --out map.csv
vicerpf extract <game>/navmeshes.rpf -r -p "*.znv" -o tiles
sh tools/places/make.sh map.csv tiles
```

## Releases

Run the **build** workflow with a version such as `1.0.0`. It builds and tests the mod and leaves a draft release with the plugin, which you publish by hand. Without a version it only builds.

## Contributing

Pull requests are welcome at [GUMOLIT/larp-rydeme](https://github.com/GUMOLIT/larp-rydeme).

## Licenses

This is a fork of [Garulf/larp-hotbox](https://github.com/Garulf/larp-hotbox) and built on its code, which has no license: the rights to it are its author's.

The layout format code and the SDK come from ViceHook, see `LICENSES/vicehook.txt` and `sdk/`.
