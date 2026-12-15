# Tests of the GTP commands setup and setup_player.
# The setup placements are not checked for being legal moves, like setup
# properties in a file (loadsgf), but each must be a piece that is left.

set(sgf "${CMAKE_CURRENT_BINARY_DIR}/setup-test.blksgf")

# Run commands in a new engine and set "output" to its responses.
function(run game commands)
    set(input "${CMAKE_CURRENT_BINARY_DIR}/setup-test-${game}.gtp")
    file(WRITE "${input}" "${commands}")
    execute_process(
        COMMAND "${ENGINE}" --game ${game} --nobook --level 1 --threads 1
            --seed 1 --quiet
        INPUT_FILE "${input}" OUTPUT_VARIABLE output ERROR_VARIABLE error
        RESULT_VARIABLE status TIMEOUT 20)
    file(REMOVE "${input}")
    if(NOT status STREQUAL "0")
        message(FATAL_ERROR "Engine exited with ${status}: ${error}")
    endif()
    set(output "${output}" PARENT_SCOPE)
endfunction()

# Get the text of the response to command "id" and check if it is a success
# (marker =) or an error (marker ?).
function(response id marker result)
    string(REGEX MATCH "\n\n[${marker}]${id}( |\n)" header "\n\n${output}")
    if(NOT header)
        message(FATAL_ERROR "Expected ${marker}${id} in: ${output}")
    endif()
    string(FIND "\n\n${output}" "${header}" start)
    string(LENGTH "\n\n${marker}${id}" prefix_length)
    math(EXPR body_start "${start} + ${prefix_length}")
    string(SUBSTRING "\n\n${output}" ${body_start} -1 tail)
    string(FIND "${tail}" "\n\n" end)
    string(SUBSTRING "${tail}" 0 ${end} body)
    string(STRIP "${body}" body)
    set(${result} "${body}" PARENT_SCOPE)
endfunction()

# Several pairs in any order and setup_player. Errors in the arguments change
# nothing. A piece that is not left leaves the position undefined, clear_board
# makes setup work again. Overlapping pieces are accepted.
run(classic "1 setup 1 b19,c19 1 a20 2 t20
2 setup_player 2
3 all_legal 2
4 reg_genmove 2
5 savesgf \"${sgf}\"
6 showboard
7 setup 3 t1 x zz
8 setup 3 null
9 setup 3 t1 4
10 setup_player x
11 showboard
12 setup 3 e5 4 e5,f5
13 setup 3 t1
14 clear_board
15 setup 1 a20 2 t20
")
foreach(id 1 2 5 12 14 15)
    response(${id} "=" ignored)
endforeach()
foreach(id 7 8 9 10 13)
    response(${id} "?" ignored)
endforeach()
response(3 "=" legal)
response(4 "=" move)
string(FIND "\n${legal}\n" "\n${move}\n" found)
if(found LESS 0)
    message(FATAL_ERROR "Move is not legal: ${move}")
endif()
response(6 "=" board_before)
response(11 "=" board_after_errors)
if(NOT board_before STREQUAL board_after_errors)
    message(FATAL_ERROR "A rejected command changed the position")
endif()

# The saved position gives the same legal moves after loadsgf
run(classic "1 loadsgf \"${sgf}\"
2 all_legal 2
")
file(REMOVE "${sgf}")
response(2 "=" legal_loaded)
if(NOT legal STREQUAL legal_loaded)
    message(FATAL_ERROR "setup and loadsgf differ")
endif()

# After moves, the position becomes a setup and cannot be undone. After an
# error, clear_board makes setup work again.
run(classic "1 play 1 a20
2 setup 2 t20
3 undo
")
response(2 "=" ignored)
response(3 "?" ignored)
run(classic "1 play 1 a20
2 setup 2 t20 2 t1
3 clear_board
4 setup 1 a20
")
response(1 "=" ignored)
response(2 "?" ignored)
response(3 "=" ignored)
response(4 "=" ignored)

# Color 4 does not exist in Trigon Three-Player
run(trigon_3 "1 setup_player 4
2 setup_player 3
")
response(1 "?" ignored)
response(2 "=" ignored)

# Junior has two instances of each piece
run(junior "1 setup b a1,b1,c1,d1,e1 b a2,b2,c2,d2,e2
2 setup b a3,b3,c3,d3,e3
")
response(1 "=" ignored)
response(2 "?" ignored)
