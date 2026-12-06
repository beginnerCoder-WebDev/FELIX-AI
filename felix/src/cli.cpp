#include "cli.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <stdexcept>

namespace rl {

namespace {

// What to type differs between Windows and macOS/Linux, so the help shows the one for this computer.
#ifdef _WIN32
#define FELIX_FULL_PATH ".\\build\\felix_agent.exe"
#define FELIX_SETUP "powershell -ExecutionPolicy Bypass -File .\\setup-shortcuts.ps1"
#else
#define FELIX_FULL_PATH "./build/felix_agent"
#define FELIX_SETUP "./setup-shortcuts.sh"
#endif

const char* kOverview =
    "felix - the F.E.L.I.X. AI program: drives robots in the simulator and trains their AI brains.\n"
    "\n"
    "WHAT TO TYPE\n"
    "  Every command in this help starts with the word  felix  (the name of this program).\n"
    "  felix works in any folder after a one-time setup. In the FELIX-AI folder run:\n"
    "      " FELIX_SETUP "\n"
    "  then open a NEW window. Until you do that, go to the felix folder and type the full path\n"
    "  instead of the word felix:\n"
    "      felix --mode play            becomes      " FELIX_FULL_PATH " --mode play\n"
    "  Options such as --mode or -h never work alone: they always come after felix.\n"
    "\n"
    "HOW TO USE\n"
    "  1. In another window, from the FELIX-AI folder, start a simulator in AI mode:\n"
    "       godot --path felix_sim -- --ai --realtime\n"
    "     (godot = your Godot 4.7 _console.exe; wait until it says \"listening on 0.0.0.0:9090\")\n"
    "  2. Then give felix a mode and options:\n"
    "       felix --mode MODE [options]\n"
    "\n"
    "  --mode is the ONLY required option. Every other option is optional: leave it out and the\n"
    "  default shown in parentheses is used. [options] means \"any of the optional options below\".\n"
    "\n"
    "MODES (--mode, required)\n"
    "  play          a trained brain (--model) drives; you watch\n"
    "  scripted      the hand-written driver drives (to compare with a brain)\n"
    "  random        random moves (shows how far pure luck gets)\n"
    "  exam          grades --model on mazes and levels it has never seen, then prints a score\n"
    "  test          the strict independent test of --model (moving-wall mazes and levels,\n"
    "                plain Expert mazes)\n"
    "  sweep         drives --model (or the hand-written driver) on every hand-made level and\n"
    "                prints a table\n"
    "  train         trains a new brain by evolution        (options: felix --help train)\n"
    "  ppo           trains a brain step by step with PPO   (options: felix --help ppo)\n"
    "  frc           trains robots for the FRC 2026 game    (options: felix --help frc)\n"
    "  fingerprint   prints a brain's answers to fixed inputs; run it on two computers to check\n"
    "                they compute exactly the same (no simulator needed)\n"
    "\n"
    "CHOOSE THE MAZE  (optional)\n"
    "  Without these options, the robot drives the maze that is currently selected in the Godot\n"
    "  simulator window (the one you picked there with the maze list, the buttons or keys like N,\n"
    "  R and 1-9). With them, felix picks the maze itself:\n"
    "  --difficulty D    random mazes: 1 Easy, 2 Medium, 3 Narrow, 4 Hard, 5 Expert\n"
    "                    (a new maze every drive; with --moving: 1 to 3)\n"
    "  --maze-seed M     with --difficulty: always the same maze, number M\n"
    "  --level N         a hand-made level, 1 to 6\n"
    "  --moving          mazes with moving walls\n"
    "  --moving-level N  a hand-made level with moving walls, 1 to 4\n"
    "\n"
    "CHOOSE THE BRAIN  (optional)\n"
    "  --model NAME      which brain drives (default for play, exam and test: best;\n"
    "                    for sweep: the hand-written driver). Short names for the main brains:\n"
    "                      NAME       WHAT IT IS                                FILE (in models/)\n"
    "                      best       current best: no GPS, memory, slides      felix.txt\n"
    "                      maze       plain mazes; add --guide oracle           felix_general.txt\n"
    "                      moving     moving walls (older); add --guide oracle  felix_moving.txt\n"
    "                      level1     one hand-made level each, level1 to       per_level/\n"
    "                      ...level6  level6; add --level N --guide oracle      felix_level01-06.txt\n"
    "                      frc        FRC 2026 game champion (frc_sim)          frc_champion.txt\n"
    "                    Any other brain: its file name without .txt (list them: dir models),\n"
    "                    or a full path to the file.\n"
    "  --actions N       2 = forward + turn, 3 = also slide sideways; must match the brain\n"
    "                    (default: as many as the brain file has)\n"
    "\n"
    "RULES OF THE DRIVE  (optional)\n"
    "  --episodes N      how many drives (default 20; in sweep: per level)\n"
    "  --seed S          number of the first drive (default 1); the same seed gives the same mazes\n"
    "  --guide G         oracle = a GPS-style route guide from the full maze\n"
    "                    sensed = the robot builds its own map from its sensors\n"
    "                    auto   = sensed in plain mazes, oracle in mazes with moving walls\n"
    "                    (default: the simulator's setting, normally auto without GPS)\n"
    "  --goal G          touch  = touching the goal cell counts (the simulator's default)\n"
    "                    center = the robot's centre must be inside the goal cell\n"
    "  --time-limit T    fixed = 30 s, route = scaled to the maze (the simulator's default),\n"
    "                    long = 5 minutes\n"
    "\n"
    "CONNECTION  (optional)\n"
    "  --host H          the computer running the simulator (default 127.0.0.1 = this computer)\n"
    "  --port P          the port the simulator listens on (default 9090)\n"
    "  --servers N       exam, train, ppo, frc: use N simulators on ports P, P+1, ... (much faster)\n"
    "\n"
    "EXAMPLES\n"
    "  felix --mode play --model maze --difficulty 3 --guide oracle\n"
    "  felix --mode play --model level6 --level 6 --episodes 3 --guide oracle\n"
    "  felix --mode scripted --difficulty 5 --guide oracle --actions 2\n"
    "  felix --mode exam --model maze --guide oracle\n"
    "\n"
    "MORE HELP\n"
    "  felix --help train      training by evolution (train, and the exam it uses)\n"
    "  felix --help ppo        training with PPO\n"
    "  felix --help frc        training for the FRC 2026 game\n"
    "  felix --help advanced   sensor versions, the robot's route planner, timing\n"
    "  felix --help all        everything on one page\n";

const char* kTrain =
    "TRAINING BY EVOLUTION  (--mode train; every option below is optional)\n"
    "  Trains ONE brain on endless new random mazes, from easy to hard. Every so often it takes an\n"
    "  exam on mazes it has never seen and saves the brain whenever the exam score improves.\n"
    "  Tip: start several hidden simulators at once with with_sims.sh / with_sims.ps1.\n"
    "\n"
    "  WHERE TO SAVE, WHEN TO STOP\n"
    "  --model NAME        name to save the brain under, saved in models/ (default felix_general;\n"
    "                      with --level N: felix_levelNN). A full path saves exactly there.\n"
    "  --init NAME         continue from this brain instead of starting from scratch\n"
    "  --minutes M         stop after M minutes (default: no limit)\n"
    "  --generations G     stop after G rounds (default 3000; 1000 with --level)\n"
    "  --target F          stop when the exam reaches this success rate (default 0.95)\n"
    "  --log PATH          CSV log of the progress (default logs/train_general.csv)\n"
    "  --checkpoints DIR   also save every examined brain as DIR/gen_NNNNN.txt\n"
    "\n"
    "  WHAT TO TRAIN ON\n"
    "  --level N           train on that one hand-made level only\n"
    "  --moving            train and take exams on moving-wall mazes (+ the moving levels)\n"
    "  --mazes-per-gen N   new mazes per round (default 8; more = fairer, slower)\n"
    "  --mix-static K      K plain mazes in every round (keeps the maze skills while learning\n"
    "                      moving walls)\n"
    "  --promote-at F      share of exam mazes to solve before moving to the next difficulty\n"
    "                      (default 0.9)\n"
    "  --speed-bonus B     extra score for reaching the goal fast (default 0.5; 0 = only arriving counts)\n"
    "\n"
    "  THE EXAM AND THE TEST\n"
    "  --exam-mazes N      exam mazes per difficulty (default 20; also used by --mode exam)\n"
    "  --test-mazes N      an extra independent TEST at every exam: N new mazes per difficulty, plus\n"
    "  --test-levels N       N drives on each hand-made level (default 10), plus\n"
    "  --test-static N       N plain Expert mazes (default 30). Only logged, never used to save or stop.\n"
    "\n"
    "  HOW IT LEARNS\n"
    "  --hidden A,B        sizes of the brain's middle layers (default 16,16)\n"
    "  --seed S            starting point of the random numbers (default 1)\n"
    "  --lambda N          changed copies of the brain tried per round (default 8)\n"
    "  --sigma S           how big the changes are (default 0.1; smaller to fine-tune with --init)\n"
    "  --antithetic        try the changes in mirrored +/- pairs (a fairer comparison)\n"
    "  --update U          best = keep the best copy (default); nes = every copy's score moves the\n"
    "                      brain a little (use with --antithetic)\n"
    "  --lr X              step size for --update nes (default 0.005)\n"
    "\n"
    "  EXAMPLE (Windows, 8 simulators, 1 hour):\n"
    "    .\\with_sims.ps1 --servers 8 --mode train --model my_brain --minutes 60\n";

const char* kPpo =
    "TRAINING WITH PPO  (--mode ppo; every option below is optional)\n"
    "  Learns from every single step, like a coach reviewing game tape, instead of only from\n"
    "  final scores.\n"
    "\n"
    "  --model NAME        name to save the brain under, in models/ (default felix_ppo)\n"
    "  --init NAME         start from this brain (a smaller one is widened to --hidden)\n"
    "  --hidden A,B        sizes of the brain's middle layers (default 16,16)\n"
    "  --obs V             which sensor set to train with (see felix --help advanced)\n"
    "  --symmetric         mirror-symmetric brain: a mirrored situation always gets the mirrored answer\n"
    "                      (saved as a normal brain with doubled middle layers)\n"
    "  --minutes M         stop after M minutes\n"
    "  --checkpoints DIR   folder for the training state (needed for --resume)\n"
    "  --resume            continue a stopped run from DIR/state_latest.txt\n"
    "  --steps-per-env N   steps per simulator per round (default 2048)\n"
    "  --report S          print a readable progress report every S seconds (default 120; 0 = off)\n"
    "  --timeout-penalty P a timeout counts as a failure costing P (e.g. 5, like a crash; default 0)\n"
    "  --static-share F    share of training drives on plain mazes (default 0.2)\n"
    "  --dodge F           share of moving-wall drives that start in the path of a moving wall\n"
    "                      (dodge practice; default 0)\n"
    "  --near-goal F       share of drives that start 1-4 cells from the goal (practice of the final\n"
    "                      approach; exams always start normally)\n"
    "  --retry N           drive the same maze again until the goal is reached, at most N tries\n";

const char* kFrc =
    "TRAINING FOR THE FRC 2026 GAME  (--mode frc, with frc_sim; every option below is optional)\n"
    "  Self-play: all 6 robots in every match are copies of the current champion with small changes;\n"
    "  the best ones become the next champion. Uses simulators on ports --port .. --port+N-1.\n"
    "\n"
    "  --servers N         number of frc_sim simulators\n"
    "  --model NAME        name to save the champion under, in models/\n"
    "  --init NAME         start from this champion\n"
    "  --hidden A,B        sizes of the brain's middle layers\n"
    "  --sigma S           how big the changes are\n"
    "  --minutes M         stop after M minutes\n"
    "  --checkpoints DIR   folder for the training state;  --resume continues from it\n"
    "  --log PATH          CSV log of the progress\n"
    "  --matches N         matches per round, played in pairs on the same seed\n"
    "                      (default: one per simulator)\n"
    "  --step-size X       how far the champion moves towards the best copies per round (default 1)\n"
    "  --eval-every N      rounds between progress checks against the scripted robots (default 10)\n"
    "  --opponent NAME     also check the champion against this frozen brain\n"
    "  --freeze-at N       freeze the champion of round N as that opponent\n"
    "  --report S          print a training summary every S seconds (default: off)\n";

const char* kAdvanced =
    "ADVANCED OPTIONS  (all optional)\n"
    "  --obs V             which sensor set the robot gets (default: what the brain needs):\n"
    "                        1 =  11 values: 7 distance rays, route direction, distance left, speed\n"
    "                        2 =  18: + how fast each ray's distance changes\n"
    "                        3 =  23: + where the nearest moving wall is and how it moves\n"
    "                        4 =  58: + 3 rear rays and a memory of the readings 1 s and 3 s ago\n"
    "                        5 = 112: + a two-layer memory (0.5-2 s of sensor history and\n"
    "                            predictions of the moving walls it tracks)\n"
    "                      default when training --moving: 2\n"
    "  --planner P         the robot's own route planner (with --guide sensed):\n"
    "                        old = moving walls only where seen, tracked = uses the tracked moving walls,\n"
    "                        predictive = also avoids where they will be, auto = tracked with --obs 5\n"
    "  --gps-plain on|off  with --guide auto: GPS-style guide in plain mazes (simulator default: off)\n"
    "  --gps-moving on|off with --guide auto: GPS-style guide with moving walls (simulator default: off)\n"
    "  --test-round K      test mode: 0 = the independent test (default); 1-9 = extra fresh test sets\n"
    "  --bench             print the time per brain calculation and per simulator round trip\n";

}  // namespace

bool isHelpFlag(const std::string& a) {
  return a == "-h" || a == "--help" || a == "-help" || a == "help" || a == "-?" || a == "/?" ||
         a == "/h" || a == "--h";
}

bool printUsage(const std::string& topic) {
  if (topic.empty()) {
    std::fputs(kOverview, stdout);
  } else if (topic == "train" || topic == "exam") {
    std::fputs(kTrain, stdout);
  } else if (topic == "ppo") {
    std::fputs(kPpo, stdout);
  } else if (topic == "frc") {
    std::fputs(kFrc, stdout);
  } else if (topic == "advanced") {
    std::fputs(kAdvanced, stdout);
  } else if (topic == "all") {
    std::fputs(kOverview, stdout);
    for (const char* part : {kTrain, kPpo, kFrc, kAdvanced}) {
      std::fputs("\n", stdout);
      std::fputs(part, stdout);
    }
  } else {
    std::fputs(kOverview, stdout);
    return false;
  }
  return true;
}

bool parseArgs(int argc, char** argv, Options& o) {
  for (int i = 1; i < argc; ++i) {
    std::string a = argv[i];
    auto value = [&](const char* name) -> std::string {
      if (i + 1 >= argc) throw std::invalid_argument(std::string(name) + " needs a value");
      return argv[++i];
    };
    auto number = [&](const char* name) -> int {
      std::string v = value(name);
      size_t used = 0;
      int n = 0;
      try {
        n = std::stoi(v, &used);
      } catch (const std::exception&) {
        used = 0;
      }
      if (used == 0 || used != v.size()) throw std::invalid_argument(std::string(name) + " needs a whole number, got '" + v + "'");
      return n;
    };
    if (a == "--mode") o.mode = value("--mode");
    else if (a == "--host") o.host = value("--host");
    else if (a == "--port") o.port = number("--port");
    else if (a == "--model") o.model = value("--model");
    else if (a == "--episodes") o.episodes = number("--episodes");
    else if (a == "--seed") o.seed = static_cast<unsigned>(number("--seed"));
    else if (a == "--generations") o.generations = number("--generations");
    else if (a == "--level") {
      o.level = number("--level");
      if (o.level < 1) throw std::invalid_argument("--level counts from 1");
    } else if (a == "--log") o.log = value("--log");
    else if (a == "--difficulty") {
      o.difficulty = number("--difficulty");
      if (o.difficulty < 1) throw std::invalid_argument("--difficulty counts from 1");
    } else if (a == "--maze-seed") {
      o.mazeSeed = number("--maze-seed");
      if (o.mazeSeed < 0) throw std::invalid_argument("--maze-seed must be 0 or more");
    } else if (a == "--servers") {
      o.servers = number("--servers");
      if (o.servers < 1 || o.servers > 64) throw std::invalid_argument("--servers must be 1 to 64");
    } else if (a == "--minutes") {
      std::string v = value("--minutes");
      try {
        o.minutes = std::stod(v);
      } catch (const std::exception&) {
        throw std::invalid_argument("--minutes needs a number, got '" + v + "'");
      }
    } else if (a == "--moving") {
      o.moving = true;
    } else if (a == "--moving-level") {
      o.movingLevel = number("--moving-level");
      if (o.movingLevel < 1) throw std::invalid_argument("--moving-level counts from 1");
    } else if (a == "--actions") {
      o.actions = number("--actions");
      if (o.actions != 2 && o.actions != 3) throw std::invalid_argument("--actions must be 2 or 3");
    } else if (a == "--obs") {
      o.obs = number("--obs");
      if (o.obs < 1 || o.obs > 5) throw std::invalid_argument("--obs must be 1, 2, 3, 4 or 5");
    } else if (a == "--init") {
      o.init = value("--init");
    } else if (a == "--test-mazes") {
      o.testMazes = number("--test-mazes");
    } else if (a == "--test-levels") {
      o.testLevels = number("--test-levels");
    } else if (a == "--test-static") {
      o.testStatic = number("--test-static");
    } else if (a == "--mix-static") {
      o.mixStatic = number("--mix-static");
    } else if (a == "--update") {
      o.update = value("--update");
      if (o.update != "best" && o.update != "nes") throw std::invalid_argument("--update must be best or nes");
    } else if (a == "--lr") {
      std::string v = value("--lr");
      try {
        o.lr = std::stod(v);
      } catch (const std::exception&) {
        o.lr = -1;
      }
      if (!(o.lr > 0 && o.lr < 1)) throw std::invalid_argument("--lr needs a number between 0 and 1");
    } else if (a == "--lambda") {
      o.lambda = number("--lambda");
      if (o.lambda < 2 || o.lambda > 256) throw std::invalid_argument("--lambda must be 2 to 256");
    } else if (a == "--antithetic") {
      o.antithetic = true;
    } else if (a == "--checkpoints") {
      o.checkpoints = value("--checkpoints");
    } else if (a == "--promote-at") {
      std::string v = value("--promote-at");
      try {
        o.promoteAt = std::stod(v);
      } catch (const std::exception&) {
        o.promoteAt = -1;
      }
      if (!(o.promoteAt > 0 && o.promoteAt <= 1)) throw std::invalid_argument("--promote-at needs a number between 0 and 1");
    } else if (a == "--target" || a == "--sigma") {
      std::string name = a, v = value(a.c_str());
      double x = -1;
      try {
        x = std::stod(v);
      } catch (const std::exception&) {
      }
      if (!(x > 0 && x <= 1)) throw std::invalid_argument(name + " needs a number between 0 and 1, got '" + v + "'");
      (name == "--target" ? o.target : o.sigma) = x;
    } else if (a == "--speed-bonus") {
      std::string v = value("--speed-bonus");
      try {
        o.speedBonus = std::stod(v);
      } catch (const std::exception&) {
        o.speedBonus = -1;
      }
      if (o.speedBonus < 0 || o.speedBonus > 10) throw std::invalid_argument("--speed-bonus needs a number from 0 to 10");
    } else if (a == "--exam-mazes") {
      o.examMazes = number("--exam-mazes");
      if (o.examMazes < 1) throw std::invalid_argument("--exam-mazes must be 1 or more");
    } else if (a == "--mazes-per-gen") {
      o.mazesPerGen = number("--mazes-per-gen");
      if (o.mazesPerGen < 2) throw std::invalid_argument("--mazes-per-gen must be 2 or more");
    } else if (a == "--hidden") {
      std::string v = value("--hidden");
      o.hidden.clear();
      size_t start = 0;
      for (;;) {
        size_t comma = v.find(',', start);
        std::string part = v.substr(start, comma == std::string::npos ? std::string::npos : comma - start);
        int n = 0;
        try {
          n = std::stoi(part);
        } catch (const std::exception&) {
        }
        if (n < 1 || n > 1024) throw std::invalid_argument("--hidden needs sizes like 16,16 (got '" + v + "')");
        o.hidden.push_back(n);
        if (comma == std::string::npos) break;
        start = comma + 1;
      }
    }
    else if (a == "--resume") o.resume = true;
    else if (a == "--symmetric") o.symmetric = true;
    else if (a == "--opponent") o.opponent = value("--opponent");
    else if (a == "--freeze-at") o.freezeAt = number("--freeze-at");
    else if (a == "--matches") {
      o.matches = number("--matches");
      if (o.matches < 2) throw std::invalid_argument("--matches must be 2 or more");
    } else if (a == "--step-size") {
      std::string v = value("--step-size");
      try {
        o.stepSize = std::stod(v);
      } catch (const std::exception&) {
        o.stepSize = -1;
      }
      if (!(o.stepSize > 0 && o.stepSize <= 1)) throw std::invalid_argument("--step-size needs a number between 0 and 1");
    }
    else if (a == "--eval-every") {
      o.evalEvery = number("--eval-every");
      if (o.evalEvery < 0) throw std::invalid_argument("--eval-every must be 0 or more");
    }
    else if (a == "--timeout-penalty") {
      std::string v = value("--timeout-penalty");
      try {
        o.timeoutPenalty = std::stod(v);
      } catch (const std::exception&) {
        o.timeoutPenalty = -1;
      }
      if (!(o.timeoutPenalty >= 0 && o.timeoutPenalty <= 100)) throw std::invalid_argument("--timeout-penalty needs a number from 0 to 100");
    } else if (a == "--near-goal") {
      std::string v = value("--near-goal");
      try {
        o.nearGoal = std::stod(v);
      } catch (const std::exception&) {
        o.nearGoal = -1;
      }
      if (!(o.nearGoal >= 0 && o.nearGoal <= 1)) throw std::invalid_argument("--near-goal needs a number from 0 to 1");
    } else if (a == "--report") {
      // a bare --report (last argument, or followed by another option) means every 120 s
      std::string v = (i + 1 < argc && std::string(argv[i + 1]).rfind("--", 0) != 0) ? value("--report") : std::string("120");
      try {
        o.report = std::stod(v);
      } catch (const std::exception&) {
        o.report = -2;
      }
      if (!(o.report >= 0 && o.report <= 86400)) throw std::invalid_argument("--report needs a number of seconds (0 = off)");
    } else if (a == "--dodge") {
      std::string v = value("--dodge");
      try {
        o.dodge = std::stod(v);
      } catch (const std::exception&) {
        o.dodge = -1;
      }
      if (!(o.dodge >= 0 && o.dodge <= 1)) throw std::invalid_argument("--dodge needs a number from 0 to 1");
    } else if (a == "--retry") {
      o.retry = number("--retry");
      if (o.retry < 0 || o.retry > 1000) throw std::invalid_argument("--retry must be 0 to 1000");
    } else if (a == "--static-share") {
      std::string v = value("--static-share");
      try {
        o.staticShare = std::stod(v);
      } catch (const std::exception&) {
        o.staticShare = -1;
      }
      if (!(o.staticShare >= 0 && o.staticShare <= 1)) throw std::invalid_argument("--static-share needs a number from 0 to 1");
    } else if (a == "--gps-plain" || a == "--gps-moving") {
      std::string v = value(a.c_str());
      if (v != "on" && v != "off") throw std::invalid_argument(a + " must be on or off");
      (a == "--gps-plain" ? o.gpsPlain : o.gpsMoving) = v;
    } else if (a == "--goal") {
      o.goal = value("--goal");
      if (o.goal != "center" && o.goal != "touch") throw std::invalid_argument("--goal must be center or touch");
    } else if (a == "--planner") {
      o.planner = value("--planner");
      if (o.planner != "old" && o.planner != "tracked" && o.planner != "predictive" && o.planner != "auto")
        throw std::invalid_argument("--planner must be old, tracked, predictive or auto");
    } else if (a == "--guide") {
      o.guide = value("--guide");
      if (o.guide != "oracle" && o.guide != "sensed" && o.guide != "auto")
        throw std::invalid_argument("--guide must be oracle, sensed or auto");
    } else if (a == "--time-limit") {
      o.timeLimit = value("--time-limit");
      if (o.timeLimit != "fixed" && o.timeLimit != "route" && o.timeLimit != "long")
        throw std::invalid_argument("--time-limit must be fixed, route or long");
    }
    else if (a == "--steps-per-env") {
      o.stepsPerEnv = number("--steps-per-env");
      if (o.stepsPerEnv < 16) throw std::invalid_argument("--steps-per-env must be 16 or more");
    } else if (a == "--test-round") {
      o.testRound = number("--test-round");
      if (o.testRound < 0 || o.testRound > 9) throw std::invalid_argument("--test-round must be 0 to 9");
    }
    else if (a == "--bench") o.bench = true;
    else if (isHelpFlag(a)) {
      o.help = true;  // "felix --help train" shows the help on one topic
      if (i + 1 < argc && argv[i + 1][0] != '-') o.helpTopic = argv[++i];
      return false;
    }
    else throw std::invalid_argument("unknown option " + a);
  }
  return o.mode == "random" || o.mode == "scripted" || o.mode == "play" || o.mode == "train" ||
         o.mode == "sweep" || o.mode == "fingerprint" || o.mode == "exam" ||
         o.mode == "ppo" || o.mode == "test" || o.mode == "frc";
}

namespace {

namespace fs = std::filesystem;

std::string g_programDir;  // folder of felix_agent itself (felix/build), if known

// Folders that may hold the brains: models/ in the current folder, then felix/models next to the program.
std::vector<fs::path> modelFolders() {
  std::vector<fs::path> dirs = {fs::path("models")};
  if (!g_programDir.empty()) {
    std::error_code ec;
    fs::path d = fs::weakly_canonical(fs::path(g_programDir) / ".." / "models", ec);
    if (!ec) dirs.push_back(d);
  }
  return dirs;
}

// Short, clear names for the main brains (the files keep their names, so nothing else breaks).
struct ShortName {
  const char* name;
  const char* file;
};
const ShortName kShortNames[] = {
    {"best", "felix"},          // the current best brain: no GPS, memory, can slide sideways
    {"maze", "felix_general"},  // plain mazes, with the GPS-style route guide
    {"moving", "felix_moving"}, // mazes with moving walls (older)
    {"level1", "felix_level01"}, {"level2", "felix_level02"}, {"level3", "felix_level03"},
    {"level4", "felix_level04"}, {"level5", "felix_level05"}, {"level6", "felix_level06"},
    {"frc", "frc_champion"},    // the FRC 2026 game champion (for frc_sim)
};

const char* shortNameFile(const std::string& name) {
  for (const ShortName& s : kShortNames)
    if (name == s.name) return s.file;
  return nullptr;
}

bool isFile(const fs::path& p) {
  std::error_code ec;
  return fs::is_regular_file(p, ec);
}

// "Brains in ...: felix, felix_general, ..." for the error message.
std::string availableModels() {
  for (const fs::path& dir : modelFolders()) {
    std::error_code ec;
    if (!fs::is_directory(dir, ec)) continue;
    std::vector<std::string> names;
    for (const char* sub : {"", "per_level"}) {
      fs::path d = sub[0] ? dir / sub : dir;
      if (!fs::is_directory(d, ec)) continue;
      for (const auto& e : fs::directory_iterator(d, ec))
        if (e.is_regular_file() && e.path().extension() == ".txt") names.push_back(e.path().stem().string());
    }
    if (names.empty()) continue;
    std::sort(names.begin(), names.end());
    std::string list;
    for (const std::string& n : names) list += (list.empty() ? "" : ", ") + n;
    return "Brains in " + dir.string() + ": " + list;
  }
  return "No models folder found here; run felix from the felix folder, or give the full path.";
}

const char* kShortNameHelp = "Short names: best, maze, moving, level1 ... level6, frc.";

}  // namespace

void setProgramPath(const char* argv0) {
  if (!argv0 || !argv0[0]) return;
  std::error_code ec;
  fs::path p = fs::absolute(fs::path(argv0), ec);
  if (!ec) g_programDir = p.parent_path().string();
}

std::string resolveModelForReading(const std::string& name) {
  if (name.empty()) return name;
  if (const char* file = shortNameFile(name)) return resolveModelForReading(file);  // best, maze, ...
  const fs::path given(name);
  const bool noExt = given.extension() != ".txt";  // names like felix_moving_62.5 still get ".txt"
  std::vector<fs::path> tries = {given};
  if (noExt) tries.push_back(fs::path(name + ".txt"));
  if (!given.has_parent_path()) {  // a bare name: look in the models folders too
    for (const fs::path& dir : modelFolders()) {
      for (const fs::path& d : {dir, dir / "per_level"}) {
        tries.push_back(d / name);
        if (noExt) tries.push_back(d / (name + ".txt"));
      }
    }
  }
  for (const fs::path& t : tries)
    if (isFile(t)) return t.string();
  throw std::invalid_argument("no brain called \"" + name + "\". " + kShortNameHelp + " " + availableModels());
}

std::string resolveModelForWriting(const std::string& name) {
  if (name.empty()) return name;
  if (shortNameFile(name))
    throw std::invalid_argument("\"" + name + "\" is the short name of an existing brain; choose another name to save under");
  const fs::path given(name);
  if (given.has_parent_path()) return name;  // a path: save exactly there
  const std::string file = given.extension() == ".txt" ? name : name + ".txt";
  for (const fs::path& dir : modelFolders()) {
    std::error_code ec;
    if (fs::is_directory(dir, ec)) return (dir / file).string();
  }
  return (fs::path("models") / file).string();
}

std::string defaultModelPath(int level) {
  char buf[64];
  std::snprintf(buf, sizeof buf, "models/felix_level%02d.txt", level > 0 ? level : 1);
  return buf;
}

void applyLevelOption(const Options& o, ILevelSelectable& levels) {
  if (o.level <= 0) return;
  levels.setLevel(o.level);
}

}  // namespace rl
