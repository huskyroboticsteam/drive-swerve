#!/bin/sh
SCRIPT=$(readlink -f "$0")
SCRIPTPATH=$(dirname "$SCRIPT")

cd $SCRIPTPATH

st-util > /dev/zero &
arm-none-eabi-gdb -ex "target remote localhost:4242" -ex "load" -ex "b main" -ex "c" build/drive-swerve.elf
