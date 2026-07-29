#!/bin/bash
# Copies a file to a bootable image
# First arg is file to copy 
# The second arg is where on the image to copy to (without root /)
DO_RM=0
if [ ! -d tmp_mount ]; then
  mkdir tmp_mount
  DO_RM=1
fi
guestmount -a build/bootable.img tmp_mount -m '/dev/sda1' -o uid=1000
cp $1 tmp_mount/$2
fusermount -u tmp_mount
if [[ $DO_RM != 0 ]]; then
  rm -r tmp_mount
fi
