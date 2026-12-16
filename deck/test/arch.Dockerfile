# A bare Arch Linux, as a stand-in for SteamOS: system GL and X only,
# nothing from the build environment.
FROM archlinux:latest
RUN pacman -Sy --noconfirm --needed xorg-server-xvfb xorg-xauth mesa libglvnd which && pacman -Scc --noconfirm
