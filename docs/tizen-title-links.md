# Open a film or episode on Samsung TVs

Send a Tizen view app control to `StrOrigTV1.StremioOrigin`. Use a detail URI
directly or send one string under `PAYLOAD` with the following JSON.

```json
{"values":"stremio:///detail/series/tt123/tt123:2:3"}
```

A film can use `stremio:///detail/movie/tt1254207`. The title and optional
video IDs must contain only ASCII letters, digits, underscores, colons, dots,
hyphens or tildes. Do not include stream URLs or account credentials.

Origin waits for startup and profile selection to finish. A running app can
handle the request from Home or another page, such as Discover.
If the active profile has a
matching Continue Watching card, Origin handles it like a click on that card.
Otherwise it passes the link to the existing details handler. An active player
or overlay delays the request until it closes.

## Verification

Run `SB_ASAN=1 tests/tizentitle/run.sh` for the native receiver. On a TV,
test with Origin closed, open on Home and open on Discover.
Select an episode
different from the last viewed one. Check profile selection, the episode
number and the result of returning to Home. A normal launch must not repeat
the request.

## Optional Samsung Home preview

In Settings → Playback, turn on **Share Continue Watching with Samsung Home**.
This device setting starts off and resets on sign-out. Sharing requires one
unlocked, non-child profile. A preview is visible to other TV apps, and artwork
requests can disclose IMDb IDs to the artwork provider.

The publisher takes up to three cards from the current Continue Watching list.
It accepts IMDb movie IDs and series IDs with a numeric season and episode.
It generates artwork URLs from those IDs and includes progress when available.
It never copies stream URLs, addon URLs, account keys or profile identifiers.

Origin checks the list on entering the background and periodically while running.
It requests removal of the Continue Watching section when the list empties,
sharing is disabled, the user signs out or the profile becomes ineligible.
Writes use the TV's optional
ContentDBAPI. Delivery and removal depend on the TV accepting the update.
A failed write is retried once. The last successful preview can remain on the
device after an error or forced shutdown.

Treat published titles, progress and links as shared TV data. On a Tizen 9
Frame, a reader signed with a different certificate could read preview data.
The ContentDBAPI methods used here have no known public compatibility guarantee.

Keep one writer for the package. Origin currently supplies only Continue Watching.
Register future public sections with `preview_set_other_sections` whenever they
change. They stay in the snapshot when a user disables Continue Watching.
A separate writer could overwrite them. The TV returns a different schema, so
do not send its stored records back as input.

This is a Smart Hub preview. Samsung's separate Continue Watching endpoint did
not return a test tile on a Tizen 9 Frame. A compatible launcher needs a preview
reader. Availability and display in the stock Samsung launcher are unverified.

Run `SB_ASAN=1 tests/tizenpreview/run.sh` for the publisher tests. Their library
and profile inputs are synthetic. The last two JSON snapshots show a mixed
preview and the same preview after opt-out.
