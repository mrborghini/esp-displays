#!/bin/bash

TARGET_ARCH=esp32c3
TARGET_DEVICE=/dev/ttyACM0

export IDF_PATH="$HOME/esp/esp-idf"
source "$IDF_PATH/export.sh"

idf.py set-target $TARGET_ARCH
idf.py build
idf.py -p $TARGET_DEVICE flash