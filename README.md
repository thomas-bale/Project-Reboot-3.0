## IMPORTANT: discord.gg/reboot is NOT us anymore!

# New discord at discord.gg/rebootmp
# Thanks for all the support over the past years.

![Banner](https://i.imgur.com/p0P4tcI.png)

Project Reboot is a tough battled and widely used game server for Fortnite.

Below are the key points about this project:

## Features

1. **S3-S15 Support**: The project includes support for Fortnite seasons 3 through 15.
2. **S1-S2 & S16-S19 Compatibility**: Seasons 1 and 2, and Season 16 through 19 might not work perfectly.
3. **S20+ Branch**: We have an alternate branch if you really want to test S20. It is currently unstable though.
4. **Rewrite and Improvements**: Project Reboot is a rewrite of the original Universal Walking Simulator. It's an ongoing effort to enhance and optimize the gameplay experience.
5. **Lategame Enhancements**: Although still missing some features from the old project, lategame improvements are planned for the future.

## Installation

1. Clone this repository: `git clone https://github.com/Milxnor/Project-Reboot-3.0.git`
2. Build the project using your preferred build tools. (Use Visual Studio 2022)
3. Run the server using the Reboot Launcher.

## Local Solo practice on 4.5

Build the x64 Release game server and select that DLL for the local host in Reboot Launcher. Start the host with `REBOOT_SOLO_BOTS` set to a number from `1` to `20` in its environment. The default is zero. This uses the standard Solo playlist and spawns practice opponents at the available warmup player starts.

The opponents use simple patrol and pursuit, line of sight, a reaction delay, and simulated damage. Looting, navigation around complex terrain, and storm strategy are outside this prototype. The standalone policy can be checked on macOS with `clang++ -std=c++17 -Wall -Wextra -Werror tests/solo-practice-policy.cpp -o /tmp/reboot-solo-policy && /tmp/reboot-solo-policy`.

## Contributing

Contributions are welcome! Feel free to create pull requests or report issues on the GitHub repository.

## License

This project is licensed under the BSD-3-Clause license.

---

**Note**: Project Reboot is a work in progress, and further updates and enhancements are planned. Explore, experiment, and contribute to make it even better! 🚀
