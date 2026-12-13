include ./NickelHook/NickelHook.mk

override LIBRARY  := libNickelGrid.so
override SOURCES  += $(wildcard src/*.cc)
override CFLAGS   += -Wall -Wextra -Werror -Wno-missing-field-initializers -fvisibility=hidden
override CXXFLAGS += -Wall -Wextra -Werror -Wno-missing-field-initializers -fvisibility=hidden -fvisibility-inlines-hidden
override PKGCONF  += Qt5Widgets
override LDFLAGS  += -lQt5Sql
override KOBOROOT += res/menu:/mnt/onboard/.adds/nm/nickelgrid
override KOBOROOT += LICENSE:/mnt/onboard/.adds/NickelGrid/LICENSE
override KOBOROOT += res/nickelhook-license.txt:/mnt/onboard/.adds/NickelGrid/LICENSE-NickelHook

include ./NickelHook/NickelHook.mk
