#!/bin/sh
# run from the shaders folder
glslc block.vert -o block_v.spv
glslc block.frag -o block_f.spv
glslc font.vert  -o font_v.spv
glslc font.frag  -o font_f.spv
