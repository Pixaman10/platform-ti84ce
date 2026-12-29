NAME = PLATFORM
DESCRIPTION = "Original TI-84 Plus CE platformer demo"
COMPRESSED = NO
ARCHIVED = YES

CFLAGS = -Wall -Wextra -Oz
CXXFLAGS = -Wall -Wextra -Oz

include $(shell cedev-config --makefile)
