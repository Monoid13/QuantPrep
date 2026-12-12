# Toilet Trading

(Formerly Toilet Prep and QuantPrep; existing installs keep their data.)

A C++ / Qt Quick mobile app for preparing for quant trading interviews and online assessments.
It runs on Android and iOS, and on desktop for development.

## Features

**Home screen.** A bottom navigation bar switches between Practice, Study (the question bank) and Progress; Android's
back button returns to Practice before leaving the app. Practice opens with today's Daily Workout (streak, the last
seven days and a Start button or today's score) and the Review Mistakes count, then every game as an app icon in a
launcher grid, grouped into Mental maths, Probability & risk, Trading and Games. Touch and hold an icon for the
game's description and best score. Tapping the tab you are already on scrolls it back to the top.

**Game screens.** Each set-up screen starts with the game's icon and what it is about, then
its best, average and games played once there are scores, then its options; Start is pinned to the bottom of the
screen so it never needs scrolling to. Results end with Back to set-up and Play again, pinned the same way. While a
round is running, Back asks before leaving it (the round isn't scored); this can be turned off in Settings.

**Daily Workout.** One fixed set of 30 untimed questions per local calendar day: 10 arithmetic, 4 from 80 in 8,
4 number sequences, 3 probability and EV estimates, 3 options questions (one per difficulty tier), 3 order-book
questions (one per tier) and 3 Fermi order-of-magnitude choices. The questions come from seeds made from the date
alone, so everyone gets the same workout on the same date (with the same app version). A right answer scores 1 and
a close estimate ½, out of 30; after a wrong or close answer the right one and the working stay up until Continue.
The first finish of the day is recorded (End finishes early, with the rest counted as skipped); replays of a done
day and random practice workouts are not. The streak counts consecutive days with a recorded workout and stays
alive until the end of the day after the last one.

**Review Mistakes.** Every wrong answer (not skips or near misses) in 80 in 8, Number Sequences, Quick Estimates,
Probability & EV, Stats Sprint, Options Basics, Order Book and the Daily Workout is saved to a deck and brought back
on a Leitner schedule: after 1 day in box 1, 3 days in box 2 and 7 days in box 3. A right answer moves a card up a
box, and a right answer from box 3 masters it; a wrong answer (or a skip) sends it back to box 1, and missing the
same question again in a game does too. A review plays up to 20 due cards with the choices in a new order. When
nothing is due, Practise early plays the cards due next without changing the schedule. Saving can be switched off,
and the deck keeps up to 300 cards.

**Zetamac Arithmetic.** The classic 120-second speed drill. Addition, subtraction, multiplication and division
with configurable operand ranges and duration. There is no submit button: the next problem appears as soon as you
type the right answer. Results show your average time per operation and your slowest problems. (Its questions are
the classic Zetamac ones, unchanged.)

**80 in 8.** A mental-maths paper in the style of trading-firm numerical tests: 80 multiple-choice questions in
8 minutes, no calculator, no going back. Every attempt is a new random paper with ten questions from each topic:
multiplication, decimal products, division, adding and subtracting decimals, percentages, fractions, multi-step
sums and squares, drawn from 51 question templates (cubes and square roots, near-100 products, percentage
changes, fractions as decimals and more) that take turns so no paper repeats itself. Each question offers five answers whose wrong ones are near misses (one off in the last digit, a
slipped decimal point, swapped digits, the wrong sign), so it pays to work it out. With negative marking on (the
default) a wrong answer costs a point, so skip what you can't do quickly. Results break the paper down by topic and
list every wrong or skipped question with its answer.

**Number Sequences.** 20 next-term puzzles in 10 minutes, randomly generated: second differences, interleaved
sequences, Fibonacci-style recurrences, alternating operations, shifted squares and cubes, differences that are
primes or double each time, geometric and halving sequences, primes, digit sums, Collatz and more: 25 rules, each at
most once a paper. Results show each rule.

**Quick Estimates.** Three minutes of rough mental maths: type an estimate and press OK. Within 5% of the exact answer
scores a point, within 15% half a point, and every answer (or skip) moves straight on. Thirteen kinds of problem in
three levels, with awkward numbers on purpose: two- by three-digit products, division, percentages and decimals
first; then three-digit products, long division, ratios as a percentage, triple products and square roots; then
dividing by a decimal, chains like a × b ÷ c, compound growth (P × 1.07¹⁰) and four-digit products in millions.
Results show points, average error, how each kind went, and every miss with the exact answer, the 5% band and a
shortcut. Wrong answers go to Review Mistakes.

**Probability & EV.** 12 questions in 8 minutes with fresh numbers each time, half of each kind, from 40 kinds of
question (20 exact, 20 estimates), none twice in a set. Exact
questions have clean answers to give to one decimal place: dice totals, coin-pattern waiting times, reroll games,
Kelly betting, fair gambler's ruin, Bayes with counts, two-card draws and the variance of dice sums. Estimate
questions have messy answers where close is enough: at least one six, birthdays, 100 coin flips, coupon collector,
Bayes with rates, aces in a hand, biased gambler's ruin, the expected maximum, runs of heads, matching hats and
more. A sensible estimate gets full marks: within 20% of the answer (at least 5 percentage points) or 10% of a
value scores 2, within 40% (10 points) or 25% scores 1. Every answer comes with the working.

**Stats Sprint.** 20 multiple-choice statistics questions in 10 minutes, getting harder in three steps: means,
medians, variance and SD (population and sample); then combining variables (SD of a sum, a difference, a mean, a
two-asset portfolio), correlation and regression (slope, R², covariance, beta, predictions), the normal curve by
68-95-99.7, and the binomial, Poisson, uniform, exponential and geometric distributions; then confidence intervals,
sample sizes and standard errors, and annualising volatility and Sharpe ratios with √252 ≈ 16. 42 templates, none
twice in a paper; the wrong answers come from named mistakes such as adding SDs instead of variances. Results go
through every mistake with the working.

**Market Making.** The trading-interview game. Quote a bid and an ask on a hidden total (the sum of some dice,
cards, coins worth 10 a head, red-minus-black cards or numbered balls from an urn: seven kinds of game), within a
maximum width. Each round a sharp trader who knows the next item picks off
bad quotes, customers trade on your spread, and one more item is revealed. Your position settles at the true total.
Results show every quote against the fair value at the time.

**Fermi Markets.** "Make me a market": ten unknown quantities, each with a unit, and for each a bid (your low) and an
ask (your high) that should hold the truth about 80% of the time. Six are worked out from first principles and get
harder as the game goes on (seconds in 17 days, 2³⁷, 14!, C(52, 5), cube roots, compound interest, daily volatility
from annual, expected coin tosses until a run of heads); four come from a fixed bank of 36 facts (the distance to the
Moon, the height of Everest, the US population). Quotes are scored in log space: the width of the market in factors
of 10, plus 10 times each factor of 10 by which the truth falls outside it; a total of 3 factors of 10 or
more scores 0, and up to 100 points a question. An honest market scores well: a hit 2 wide scores 90, 10 wide 67, and
a market 2 wide that misses by 10% still scores 76. This interval score rewards quoting your honest 10th to 90th
percentiles. A custom keypad takes numbers in full or with
the suffixes k, M, B and T (thousand, million, billion, trillion). After each quote the truth is revealed with a
shortcut or anchor, and the results show how many truths landed inside your markets and how wide they were. An
optional 60-second clock per question keeps it brisk. The computed questions come from 33 kinds (seconds in years,
heartbeats, letter arrangements, grid paths, handshakes, poker-hand odds, birthday thresholds and more).

**Order Book.** 20 multiple-choice questions in 10 minutes on reading a depth ladder the way a trader does: up to
four levels of bids and asks with their sizes, plus the orders that arrive or the recent trade tape. They get harder
in three steps: the best bid and ask, spread and mid, and the book after one order; sweep prices, microprice and
top-of-book imbalance, and your place in the queue under price-time priority; then sequences of orders (some
marketable limits that trade before they rest), slippage against the mid or the arrival price, and reading the tape
(VWAP, net aggressive volume, upticks), 44 templates in all, none twice in a paper. Every book is generated in whole cents, so each answer is exact, and the wrong
answers come from common mistakes such as averaging prices without their sizes or flipping the microprice weights.
After a wrong answer the right one shows in green for a moment, and the results go through every mistake with the
book and the working.

**ETF Arbitrage.** A two-minute live simulation: three stocks and an ETF holding one share of each. When a stock
jumps the ETF's quote lags, so it can be bought below (or sold above) the stocks it holds. Trade both sides, keep
your delta (exposure to each stock) flat, and everything is closed out at the market at the end. An optional aid
shows the basket price.

**Options Basics.** 20 multiple-choice options questions in 10 minutes, the kind asked in trading interviews.
They get harder in three steps: payoffs and intrinsic value; put-call parity, spreads, straddles and strangles; then
the straddle rule of thumb (0.8 × σ × S × √T), delta hedging and the signs of the Greeks, plus spotting prices that
allow an arbitrage: 69 templates (covered calls, credit spreads, butterflies, the rule of 16, gamma and theta and
more), none twice in a paper. The wrong answers come from common mistakes, such as forgetting the premium or flipping a sign.
After a wrong answer the right one shows in green for a moment, and the results go through every mistake with the
working.

**Memory.** Remember squares lit on a 7 × 7 grid, or digits flashed one at a time. Each success makes the next round
longer; three mistakes end the game.

**Split Focus.** A three-minute multitasking test like those in trading-firm assessments. Mark equations true or
false (half are near misses, and each waits six seconds at most) while keeping drifting gauges inside their green
bands with a tap. It gets busier every minute: a third gauge and harder sums in the second, faster gauges with
sudden jumps in the last, plus flashing letters where you tap ALERT only for your target letter. Points are lost for
wrong or slow answers, every second a gauge spends out of its band, needless taps and wrong alerts. Results show
accuracy and reaction times for each task and how the score moved every 15 seconds.

**Pattern Matrix.** 15 picture puzzles in 10 minutes, like the abstract-reasoning tests in online assessments: a
3 × 3 grid of figures with the last one missing, to pick from five. A figure has a shape, a number of copies, a fill
and a colour (and a triangle a direction); one, two or three of them follow a rule along the rows or down the
columns: the same along each row or column, one of each in every row and column, going up or down by one, turning
90° at a time, or the third being the sum of the first two. Five puzzles at each level, and a solver makes sure
each has exactly one answer. Results show the score by level and every miss with the answer filled in and its
rules. These puzzles don't go to Review Mistakes.

**Balloon Risk.** A risk-taking game like the ones in trading-firm assessments. Pump ten balloons for points and
bank before they pop: a popped balloon loses everything in it. A balloon starts at size 0 and every pump adds 1
to its size, which is its points. Each balloon is one of four colours, and every game gives each colour a pop
chance per pump in a different band (10-20%, 20-30%, 30-40% and 40-50%), shuffled between colours, so any colour
can be the safest.

- **Secret odds:** the pop chances are not shown. Estimate them from the pops you see; the game keeps a running
  tally per colour.
- **Results** separate luck from skill: the expected value of your stopping decisions against the optimal plan,
  balloon by balloon, with the rule behind it (keep pumping while the pumps in the balloon are fewer than (1 − p) / p).

**Edge & Sizing.** A bankroll of $1,000 and 20 gambles. Each offer is an event and a payout, such as "roll two
dice, you win on 9 or more, pays 3 to 1": work out the chance (stated at first in eight different settings, then counted from dice, cards, coins and
urns, 22 kinds of event), decide whether the bet has an edge, and choose a stake of up to half the bankroll, or pass. About a third of
the offers are bad bets. The score is Kelly efficiency: the expected growth your stakes give the bankroll against
that of the Kelly stake (f* = edge / odds), so 100% is perfect sizing, passing everything scores 0 and reckless
over-betting goes negative. Results compare your bankroll with Kelly's on the same outcomes and review every offer
with the working. An optional 20-second clock keeps it brisk.

**Question Bank.** Your own interview questions, with answers, hints and worked solutions. It starts empty: add
questions on the device, import them as JSON, or bundle them in `app/data/questions.json`.

- **Highlighting.** Long-press a word and drag to select, then pick a colour (or Copy). Tap a highlight to recolour or
  remove it. Tap ✎ for the highlighter pen: drag straight across the text to paint, or choose Erase. Works with touch
  on Android and iOS and with the mouse on desktop.
- **Notes and stars.** Keep your working for each question, and star questions to find them later.
- **Photos.** Take a photo of your working or the answer with the camera, or add one from your photo library.
  Photos are stored on the device with the question; tap one to view it full screen and zoom.
- **Images on new questions.** The Add question form has an Images section: **Add image** (or **Take photo**) attaches
  a diagram, a screenshot of the question or a photo of the answer before the question is saved. Images are copied
  into the app's own data folder straight away, kept with the question on save (and in backups), and dropped if you
  leave without saving. Editing a question adds or removes its images on Save.
- **Answer checking.** Answers match by value, so `1/6`, `2/12`, `0.167` and `16.7%` are all accepted. Answers rounded
  to fewer than three significant figures are reported as close.
- **Filters.** Search by text, tags or your notes, and filter by category, difficulty, status, starred, or
  questions with highlights and notes.

**Hold'em Lab (poker).** No-limit Texas Hold'em against bots with distinct styles (shark, tight-aggressive,
loose-aggressive, nit, calling station, maniac, weak-tight) that bluff, tilt and adapt to how you play. Bots only
use public information.

- **Coach:** suggests a move with plain-language reasons, shows your chance to win against the equity you need,
  and grades every decision (best, good, inaccuracy, mistake, blunder) with its estimated cost in big blinds.
- **Cash games or tournaments** with rising blinds, 1 to 8 opponents, adjustable stacks and speed.
- **Drills:** preflop decisions, equity estimates, pot odds, counting outs and reading showdowns.
- **Learn:** a beginner's course from the rules to strategy, plus opening-range charts for every seat.
- **Stats:** win rate, coach grades, your most common leaks, results by position, and a replay of every hand
  with the coach's notes.

The poker engine comes from the Hold'em Lab project and lives in `poker/` as a plain C++17 library.

**Progress.** Personal bests, averages and score history, plus question-bank progress by category.

**Settings.** The gear at the top of Practice, Study and Progress opens Settings: whether Back asks before leaving a
round, whether wrong answers are saved for Review Mistakes, a Reset for each game's scores on its own (Daily Workout's
also resets the streak), backups, resetting all statistics, and the app version.

**Look and feel.** A calm dark Material 3 look with a soft tonal glow at the top of each page, shaded app icons, game set-ups tinted in the game's colour, and short (under 200 ms) page transitions, score count-ups and selection fades; Settings › Display › Reduce motion turns all of these animations off.

**Back up & restore.** In Settings › Data, Export backup saves everything in one `.json` file: your questions,
notes, highlights, solved and review marks, photos, game scores, daily workouts, the mistake deck, poker history and
settings. Import backup restores
it on a reinstalled app or a new phone, replacing what is there; a safety copy of the current data is kept first, so
the import can be undone. On iPhone the backup is saved to Files › On My iPhone › Toilet Trading.

## Screen sizes

The layout adapts to the device:

- Phones get the whole screen. On desktop the window opens at a phone-like size (440 wide, up to 900 tall) that
  fits the monitor, and can be resized down to 360×560 or maximised. Qt applies Windows display scaling itself.
- Content stays clear of the status bar, navigation or gesture bar and notches. On Qt 6.9 and later this uses
  `QWindow::safeAreaMargins()`; on older versions it compares the window with the screen's available area, which
  covers Android 15's edge-to-edge mode.
- The Zetamac keypad scales with the screen height. In landscape the problem and keypad sit side by side.
- On tablets and wide windows, content is limited to a readable column width and centred.
- The launcher grid has four icons across a phone and more on wider screens.

## Project layout

```
poker/           Hold'em engine: table, hand evaluator, equity, bots, coach, drills, course (no Qt dependency)
core/            Portable C++17 logic (no Qt dependency)
  include/quantcore/   arithmetic (Zetamac), rational, answer_check, highlights, estimation, statistics, options,
                       betting, multitask, matrix, orderbook, fermi, random, calendar, drill, leitner, workout
tests/           Unit tests for the engines (CTest)
app/
  src/           Qt controllers exposed to QML (ZetamacGame, QuestionBank, StatsStore, DeviceInsets,
                 PokerData, PokerGame, PokerDrill, EstimationGame, StatsSprintGame, OptionsGame,
                 BettingGame, MultitaskGame, MatrixGame, OrderBookGame, FermiMarkets, DrillRunner, DailyWorkout,
                 MistakeDeck, ReviewSession)
  qml/           User interface
  data/questions.json  Bundled question bank
```

The drill generator, answer matching and highlight logic live in `core/`, so it can be tested and reused without Qt. The `app/` layer adds timers,
settings persistence and the UI.

## Building

You need Qt 6.4 or later with the Qt Quick, Qt Quick Controls and Qt Qml modules, plus CMake 3.21 or later.
Qt Multimedia (6.6 or later) is optional: with it, the question bank can take photos with the camera; without
it, photos can still be added from the photo library.

### Desktop (for development)

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=/path/to/Qt/6.x/gcc_64
```

```bash
cmake --build build -j
```

```bash
ctest --test-dir build --output-on-failure
```

```bash
./build/app/QuantPrep
```

To build and test only the core library without Qt, add `-DQUANTPREP_BUILD_APP=OFF` to the first command.

To try the Daily Workout, streaks and review due dates on other days, set `QUANTPREP_TODAY=YYYY-MM-DD` in the
environment; the app then takes that as the local date.

### Android

Install the Android SDK and NDK through Qt Creator or the Qt Maintenance Tool, open `CMakeLists.txt` in Qt Creator,
select an Android kit and press Run. From the command line, use the Android kit's `qt-cmake`:

```bash
/path/to/Qt/6.x/android_arm64_v8a/bin/qt-cmake -S . -B build-android -DCMAKE_BUILD_TYPE=Release -DQT_HOST_PATH=/path/to/Qt/6.x/gcc_64 -DANDROID_SDK_ROOT=$ANDROID_SDK_ROOT -DANDROID_NDK_ROOT=$ANDROID_NDK_ROOT
```

```bash
cmake --build build-android --target apk
```

The APK is written under `build-android/app/android-build/`.

### iOS

```bash
/path/to/Qt/6.x/ios/bin/qt-cmake -S . -B build-ios -G Xcode
```

Open `build-ios/QuantPrep.xcodeproj` in Xcode, choose your signing team and run on a device or simulator.

### Ready-made builds (GitHub Actions)

`.github/workflows/release.yml` builds the apps on GitHub. Every push to a branch other than `main` produces
them under **Actions > the run > Artifacts**, and pushing a `v*` tag attaches them to a release.

- **Android:** `ToiletTrading-<version>-android-arm64.apk`. Open it on the phone to install.
- **iPhone:** `ToiletTrading-<version>-ios.zip`, holding an unsigned `.ipa` and `HOW-TO-INSTALL.txt`. Apple only runs
  signed apps, so install the `.ipa` with a sideloading tool such as [Sideloadly](https://sideloadly.io) or AltStore,
  which signs it with your Apple ID. With a free Apple ID the app has to be reinstalled every 7 days.
- **Windows:** `ToiletTrading-<version>-windows-x64.zip` (Actions artifact `ToiletTrading-windows`, or the Releases
  page for tagged versions). Unzip it anywhere and run `ToiletTrading.exe`; no installer is needed. Windows may show
  a SmartScreen warning because the exe is unsigned: choose **More info > Run anyway**.

## Adding questions

You can add questions in three ways:

1. **Bundled with the app.** Add them to `app/data/questions.json` before building.
2. **On the device.** Tap **+ Add** in the Question Bank.
3. **Import.** Paste JSON into **Import** in the Question Bank. Questions added on the device can be copied back out
   as JSON from the same screen.

Format (only `question` is required):

```json
{
  "version": 1,
  "questions": [
    {
      "id": "dice-sum-7",
      "category": "Probability",
      "difficulty": "Easy",
      "source": "Jane Street",
      "question": "Two fair dice are rolled. What is the probability the sum is 7?",
      "answer": "1/6",
      "accept": ["one sixth"],
      "hint": "Count the ordered pairs.",
      "solution": "6 of the 36 equally likely outcomes sum to 7.",
      "tags": ["dice"]
    }
  ]
}
```

A bare array of question objects also works. If `id` is omitted, one is derived from the question text.
Numeric answers are matched by value, so `1/6`, `2/12`, `0.167` and `16.7%` all count. `accept` lists other
spellings that also count, and `value` gives a number for answers with no exact decimal form (for example
`"answer": "e", "value": 2.718281828`). Text answers are compared case-insensitively. Questions without an `answer`
just show their solution. Difficulty filters expect `Easy`, `Medium` or `Hard`.

## Deleting questions

Open a question and tap **Delete question**, or long-press it in the list. Built-in questions you delete are
hidden rather than removed from the app, and **Restore deleted questions** at the bottom of the list brings them
back.

## Data storage

Scores (`stats.json`, with Daily Workout results under `daily`, each with its date), the mistake deck
(`review.json`; one that cannot be read is moved aside to `review.corrupt.json`), user questions
(`questions.json`) and per-question progress, stars, notes and highlights (`progress.json`) are stored in the
platform's app data directory. Highlights store the text they cover, so they
are moved or dropped correctly if a question's wording changes. Poker settings, progress, hand history and
opponent reads are stored under `poker/` in the same folder. Game settings are stored with `QSettings`.
