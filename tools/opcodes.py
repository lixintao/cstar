"""The C* instruction set: one table that documents every opcode.

    python tools/opcodes.py          writes docs/opcodes.md and refreshes the one-line
                                     comment above each "case N:" in src/interpreter/op_*.cpp

Edit the table here (not the generated files) when an opcode is added or changed.  An
instruction is an ORDER {F, X, Y}: F is the opcode, X and Y its operands.  The interpreter
is a stack machine; each process has its own stack in the simulated memory S (with RS
holding float values).  Below, [T] is the word on top of the stack, [T-1] the one under it,
and S[a] the memory word at address a.  A float on the stack or in memory is the tag value
RTAG in S with the number in RS.  DISPLAY[l] is the frame base of the block at nesting
level l (the static link of Wirth's Pascal-S), so "DISPLAY[X]+Y" is the address of the
variable at offset Y in the frame of level X.
"""
import pathlib
import re

ROOT = pathlib.Path(__file__).resolve().parent.parent

# opcode: (name, group, meaning)
# group = the op_*.cpp file that executes it; '-' = not executed (reserved).
OPS = {
    0: ('pushstkloc', 'data', 'Push the address DISPLAY[X]+Y of a variable (for assignment or &x).'),
    1: ('pushvar', 'data', 'Push the word S[DISPLAY[X]+Y]: the value of a simple variable, or the '
                           'address held by a reference parameter.'),
    3: ('movdspbas', 'data', 'Rebuild DISPLAY[X+1..Y] from the static links of the current frame '
                             '(after a call returns into a nested block).'),
    4: ('clrchnoseq', 'process', 'Start of a forall: no children yet (NUMCHILDREN = 0); the '
                                 'parent leaves sequential mode (SEQON = false).'),
    5: ('waitall', 'process', 'End of a forall: block the parent until all its children have '
                              'ended (opcode 70 wakes it); back to sequential mode.'),
    6: ('noop', 'control', 'Do nothing. Marks the start of a source line that would otherwise share its code address with the previous line, so breakpoints and profiles can tell them apart.'),
    7: ('jmpseqon', 'control', 'Jump to Y and switch the process back to sequential time accounting.'),
    8: ('pushsys', 'data', 'Built-in value or conversion selected by Y: 5 (char) cast, 10 (int) '
                           'cast of [T] (truncates toward zero), 19 self (processor number), '
                           '20 clock (process time), 21 seqtime, 22 myid (process id), 23 constant 10.'),
    9: ('mpiinit', 'process', 'Create one process per processor for an MPI program. Emitted by the '
                              'OPEN command (commands.cpp) in front of the call of main.'),
    10: ('jmp', 'control', 'Jump to Y.'),
    11: ('popjmpfalse', 'control', 'Pop [T]; jump to Y if it is 0 (false).'),
    12: ('switch', 'control', 'Pop the switch value and search the case table at Y (pairs of '
                              'opcode 13 entries: value, then target); jump to the matching case '
                              'or the default (X = -1); halt with "case check" if none.'),
    13: ('str2stk', 'data', 'Copy the string literal STAB[X..X+Y-1] into a new memory block, '
                            'end it with 0, and push its address. (Also used as the entry format '
                            'of a switch case table, read by opcode 12.)'),
    14: ('pushfm[T]', 'data', 'Push S[[T]]: the word at the address on top of the stack.'),
    15: ('addint', 'arith', 'Integer add: [T-1] = [T-1] + [T], pop.'),
    18: ('getstkfrm', 'control', 'Allocate a call frame for function TAB[Y] and push its 8-word prefix '
                                 '(allocCallFrame); the arguments are then pushed into it.'),
    19: ('callblk', 'control', 'Call function TAB[X] whose frame (made by 18) starts at T-Y: save the '
                               'return address, display entry and old frame base, jump to the code. '
                               'A library function (ADR < 0) runs EXECLIB instead.'),
    20: ('swap', 'data', 'Exchange [T] and [T-1].'),
    21: ('pushaelstkloc', 'data', 'Array element address: [T-1] = [T-1] + ([T] - LOW) * ELSIZE for '
                                  'array ATAB[Y], with a bounds check; pop.'),
    22: ('pushvalue', 'data', 'Replace the address [T] by the Y words stored there (a struct or '
                              'array value).'),
    23: ('cpystk[T]>[T-1]', 'data', 'Copy X words from address [T] to address [T-1] (struct/array '
                                    'assignment); Y = 1 means the destination may be remote (adds '
                                    'communication delay).'),
    24: ('pushimm', 'data', 'Push the integer constant Y.'),
    26: ('cnvi2r', 'data', 'Convert the integer [T] to float.'),
    27: ('cin', 'io', 'cin >> x: read a value of type Y into the variable at address [T]; pop.'),
    28: ('outstr', 'io', 'cout << string: write the 0-terminated string at address [T] (X = 1) or '
                         'the literal STAB[[T]..] ; pop.'),
    29: ('outint', 'io', 'cout << value of type Y (int, bool, char) using the current width; pop.'),
    30: ('setwidth/prec', 'io', 'Pop [T] into the output width (Y = 1) or precision (setw, setprecision).'),
    31: ('end', 'process', 'End of main: wait for forked children, then finish the run.'),
    32: ('return', 'control', 'Return from a void function (returnFromCall).'),
    33: ('returnv', 'control', 'Return from a function; its value [T] goes to the caller.'),
    34: ('pushind', 'data', 'Replace the address [T] by the value stored there.'),
    35: ('not', 'arith', 'Logical not of [T].'),
    36: ('negate', 'arith', 'Negate [T] (int or float).'),
    37: ('outreal', 'io', 'cout << float [T] with the current width and precision; pop.'),
    38: ('stindstk', 'data', 'Store: S[[T-1]] = [T]; leave the value as the result of the assignment. '
                             'Y = 1: the destination may be remote (communication delay).'),
    45: ('cmpeq', 'arith', '[T-1] = ([T-1] == [T]), pop. Compares floats if either is a float.'),
    46: ('cmpne', 'arith', '[T-1] = ([T-1] != [T]), pop.'),
    47: ('cmplt', 'arith', '[T-1] = ([T-1] < [T]), pop.'),
    48: ('cmple', 'arith', '[T-1] = ([T-1] <= [T]), pop.'),
    49: ('cmpgt', 'arith', '[T-1] = ([T-1] > [T]), pop.'),
    50: ('cmpge', 'arith', '[T-1] = ([T-1] >= [T]), pop.'),
    52: ('add', 'arith', '[T-1] = [T-1] + [T], pop; checks integer and float overflow.'),
    53: ('sub', 'arith', '[T-1] = [T-1] - [T], pop.'),
    57: ('times', 'arith', '[T-1] = [T-1] * [T], pop.'),
    58: ('intdiv', 'arith', 'Integer division [T-1] / [T], pop; halts on division by zero.'),
    59: ('intmod', 'arith', 'Integer remainder [T-1] % [T], pop.'),
    63: ('outendl', 'io', 'cout << endl.'),
    66: ('send', 'channel', 'Send [T] into the stream whose address is [T-1] (stream = value). The '
                            'message arrives after the communication delay from the sender to the '
                            "stream's reader (COMMDELAY); pop both."),
    67: ('fork', 'process', 'fork (p) statement: create a child process on processor [T] that '
                            'starts at the next instruction; Y = 1 runs it at once on the parent\'s '
                            'processor (the parent waits). X = number of closure parameters.'),
    69: ('procend-fork', 'process', 'End of a forked process: release its frames, report its time to '
                                    'the parent (wakes a parent waiting in join) and terminate.'),
    70: ('procend-forall', 'process', 'End of a forall child: as 69, and wake the parent (opcode 5) '
                                      'when it is the last child.'),
    71: ('recvch[T]', 'channel', 'Receive from the stream whose address is [T]; block (or wait for the '
                              'message to arrive) if the stream is empty; the message replaces [T].'),
    73: ('pushclsr', 'data', 'Push the value of a forall index or fork closure variable (address '
                             'DISPLAY[X]+Y) copied into the process\'s own frame prefix.'),
    74: ('forall', 'process', 'Create the child process for the next group of forall indices on '
                              'processor [T] (from 79); under it are the address of the index variable, '
                              'the first index of the group, the last index and the group size. The '
                              'child gets its own copy of the index range.'),
    75: ('forgrp-test', 'process', 'forall loop test: if index [T-2] > limit [T-1], pop the loop '
                                   'values and jump to Y; checks that the group size [T] > 0.'),
    76: ('forgrp-incr', 'process', 'forall loop step: index [T-2] += group size [T]; jump back to Y '
                                   'while index <= limit.'),
    78: ('wakepar', 'process', 'A forall child created to run on its parent\'s processor first (Y = '
                               'number of parameter words) moves to its own processor and lets the '
                               'parent continue creating children.'),
    79: ('findprctb', 'process', 'Push the processor for the next child process (findProcessor: the '
                                 'least loaded processor) for forall/fork without an "@" processor.'),
    81: ('pushforindex', 'data', 'Push the forall index of this process (S[FORINDEX]).'),
    82: ('initarr', 'data', 'Initialize memory from address [T] with the constants INITABLE[X..Y-1] '
                            '(an array initializer).'),
    83: ('zeroarr', 'data', 'Clear X words from address [T] (Y = 2: as floats); pop.'),
    85: ('join', 'process', 'join statement: wait for one forked child to end (JOINSEM).'),
    86: ('testvar', 'data', 'On a multicomputer, check that the variable at address [T] is local '
                            '(TESTVAR halts on a remote reference).'),
    87: ('pushrconst', 'data', 'Push the float constant CONTABLE[Y].'),
    88: ('realdiv', 'arith', 'Float division [T-1] / [T] (converts ints), pop.'),
    89: ('noswitchon', 'control', 'Do not switch processes until 90 (makes a short sequence atomic).'),
    90: ('noswitchoff', 'control', 'Allow process switching again.'),
    91: ('stint2real', 'data', 'Store the int [T] as a float at address [T-1]; result stays on the stack.'),
    92: ('sendri', 'channel', 'As 66, sending the int [T] into a float stream (converted).'),
    93: ('duration', 'control', 'duration(n): advance the process clock by [T] time units (the '
                                'process sleeps until then); pop.'),
    94: ('tststrm', 'channel', 'Push 1 if the stream at address [T] has a message that has arrived, '
                               'else 0 (the stream test of an if/while).'),
    95: ('tststrmind', 'channel', 'As 94 for the stream variable at DISPLAY[X]+Y.'),
    96: ('tststrmstkind', 'channel', 'As 94 for a stream reached through a reference parameter.'),
    98: ('copymsg', 'data', 'Copy the Y-word value at address [T] into a new message block and '
                            'replace [T] by its address (sending a struct/array on a stream); '
                            'release the source if it was itself a message block.'),
    99: ('new', 'data', 'new T: allocate Y words (X = 1: a float) and push their address.'),
    100: ('delete', 'data', 'delete p: release the block that the pointer at address [T] points '
                            'to and set the pointer to NULL; pop.'),
    101: ('lock[T]', 'process', 'Spinlock acquire on the lock at address [T] (shared memory only): '
                                'if free, take it and pop; else spin (retry this instruction).'),
    102: ('unlock[T]', 'process', 'Spinlock release of the lock at address [T]; pop.'),
    104: ('ltincr-jmp', 'process', 'Sequential loop inside a forall group: if [T-1] < [T], '
                                   'increment [T-1] and jump to X. Y = 1: the process is a group '
                                   'representative (runs its first iteration on the parent processor).'),
    105: ('blockexit', 'control', 'Leave a nested block { ... }: release its frame when no child '
                                  'process still uses it, and restore T, B and the display.'),
    106: ('seqoff', 'control', 'Stop counting this process\'s time as sequential time.'),
    107: ('seqon', 'control', 'Count this process\'s time as sequential time again.'),
    108: ('incr', 'data', '++/+= X on the variable at address [T]; Y = 0: prefix (result is the '
                          'new value), Y = 1: postfix (result is the old value).'),
    109: ('decr', 'data', '--/-= X on the variable at address [T]; Y as for 108.'),
    110: ('add3', 'data', 'Pointer arithmetic: [T-1] = base + X * index (Y says which of [T-1], '
                          '[T] is the base); pop.'),
    111: ('pop', 'data', 'Discard [T].'),
    112: ('condrel', 'data', 'Release the Y-word block at address [T] if it is a message block '
                             '(SLOCATION = -1): a received struct/array that was copied out.'),
    113: ('cpymsg', 'data', 'As 98 without releasing the source.'),
    114: ('boolcast', 'arith', '(bool) cast: any nonzero [T] becomes 1.'),
    115: ('move', 'channel', 'move statement: the stream at address [T-1] is read on processor [T] '
                             '(its messages are delivered there); pop both.'),
    116: ('andjump', 'arith', 'Short-circuit &&: if [T] is false, leave 0 and jump to Y (skip the '
                             'right operand); else pop and evaluate the right operand.'),
    117: ('orjump', 'arith', 'Short-circuit ||: if [T] is true, leave 1 and jump to Y; else pop.'),
    119: ('launch', 'cuda', 'kernel<<<grid, block>>>(...): run kernel TAB[X] on the simulated GPU. Its '
                            'frame (made by 18) starts at T-Y; the six launch sizes (grid x, y, z, block x, '
                            'y, z) lie just below it. Pops the frame and the sizes when the kernel has run.'),
    120: ('cudaidx', 'cuda', 'Push threadIdx (Y = 0, 1, 2 for .x .y .z), blockIdx (3-5), blockDim (6-8) or '
                             'gridDim (9-11) of the GPU thread that executes it.'),
}

GROUPS = {
    'data': 'op_data.cpp: loads, stores, addresses, memory blocks',
    'arith': 'op_arith.cpp: arithmetic, comparison, logic',
    'control': 'op_control.cpp: jumps, calls, returns, blocks, time accounting',
    'process': 'op_process.cpp: forall, fork/join, process end, spinlocks',
    'channel': 'op_channel.cpp: streams (send, receive, test, move)',
    'io': 'op_io.cpp: cin and cout',
    'cuda': 'cuda.cpp: CUDA kernel launch and thread indices (the simulated GPU)',
}


def emitted_by():
    """opcode -> names of the compiler files that emit it (EMIT, EMIT1, EMIT2 calls)."""
    em = {}
    files = sorted((ROOT / 'src' / 'compiler').glob('*.cpp'))
    for p in files + [ROOT / 'src' / 'interpreter' / 'commands.cpp']:
        text = p.read_text(encoding='utf-8')
        found = re.findall(r'\bEMIT[12]?\((\d+)', text)
        # EMIT2(bx->F, ...): the opcode was chosen before
        for choice in re.findall(r'bx->F = ([^;]*);', text):
            found += re.findall(r'\b\d+', choice)
        # EMIT1(condition ? 32 : 33, ...)
        for call in re.findall(r'\bEMIT[12]?\(([^,;]*\?[^,;]*)', text):
            found += re.findall(r'[?:] *(\d+)', call)
        for op in found:
            em.setdefault(int(op), set()).add(p.name)
    return em


def write_markdown():
    em = emitted_by()
    lines = [
        '# The C* instruction set',
        '',
        '*Generated by `tools/opcodes.py` (edit the table there).*',
        '',
        'The C* compiler translates a program into instructions for a stack machine; the',
        'simulator interprets them.  An instruction is an `ORDER {F, X, Y}`: opcode `F` and',
        'operands `X` and `Y`.  Each process has its own stack in the simulated memory `S`',
        '(`RS` holds float values; a float word holds the tag `RTAG` in `S`).  Below,',
        '`[T]` is the word on top of the stack and `[T-1]` the one under it; `S[a]` is the',
        'memory word at address `a`; `DISPLAY[l]` is the frame base of the enclosing block at',
        'nesting level `l`, so `DISPLAY[X]+Y` is the address of a variable.',
        '',
        '`EXECUTE` (src/interpreter/execute.cpp) fetches the next instruction of the process',
        'that the scheduler picked and calls `OPCODE_TABLE[F]`, one of these functions:',
        '',
    ]
    for g, d in GROUPS.items():
        lines.append(f'- **{g}**: {d}')
    lines += ['', 'To trace instructions while a program runs, use the simulator commands',
              '`CODE` (list the compiled code) and `TRACE`/`STEP`; `displays.cpp` prints them.',
              '', '| Op | Name | Group | Meaning | Emitted in |', '|---:|---|---|---|---|']
    for op in sorted(OPS):
        name, grp, text = OPS[op]
        src = ', '.join(sorted(em.get(op, []))) or '—'
        lines.append(f'| {op} | `{name}` | {grp} | {text.replace("|", "/")} | {src} |')
    unused = [str(op) for op in range(128) if op not in OPS]
    lines += ['', f'Free for extensions: {", ".join(unused)}',
              '(add the function to `opcode_table.inc`, the name to `opcodes[]` in displays.cpp,',
              'and a row to this table).', '']
    (ROOT / 'docs').mkdir(exist_ok=True)
    (ROOT / 'docs' / 'opcodes.md').write_text('\n'.join(lines), encoding='utf-8', newline='\n')


CASE = re.compile(r'^( {12})case (\d+):')
MARK = '// op '


def annotate_sources():
    for g in GROUPS:
        p = ROOT / 'src' / 'interpreter' / ('cuda.cpp' if g == 'cuda' else f'op_{g}.cpp')
        text = p.read_text(newline='')
        nl = '\r\n' if '\r\n' in text else '\n'
        out = []
        for line in text.split(nl):
            m = CASE.match(line)
            if out and out[-1].strip().startswith(MARK):
                if m:
                    out.pop()          # refresh the old generated comment
            if m and int(m.group(2)) in OPS and OPS[int(m.group(2))][1] == g:
                op = int(m.group(2))
                name, _, txt = OPS[op]
                first = re.split(r'(?<=\.) ', txt)[0]
                out.append(f'{m.group(1)}{MARK}{op} {name}: {first}')
            out.append(line)
        p.write_text(nl.join(out), newline='')


def write_names():
    """Regenerate the opcode name table that displays.cpp prints in code listings and traces."""
    p = ROOT / 'src' / 'interpreter' / 'displays.cpp'
    text = p.read_text(newline='')
    nl = '\r\n' if '\r\n' in text else '\n'
    start = re.search(r'const char \*opcodes\[\d+\] = \{', text)
    end = text.index('};', start.start()) + 2
    rows = ['const char *opcodes[128] = {   // generated by tools/opcodes.py']
    for op in range(128):
        name = OPS.get(op, ('', '-', ''))[0]
        rows.append(f'        "{name}",{" " * max(1, 18 - len(name))}// {op}')
    rows.append('    };')
    p.write_text(text[:start.start()] + nl.join(rows) + text[end:], newline='')


if __name__ == '__main__':
    write_markdown()
    annotate_sources()
    write_names()
    print('wrote docs/opcodes.md, annotated op_*.cpp and the names in displays.cpp')
