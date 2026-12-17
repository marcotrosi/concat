<img width="2000" height="400" alt="concat" src="https://github.com/user-attachments/assets/cdaddc23-6104-48c0-91cb-581bf6b98851" />

# concat

Commandline program to concatenate file lines. Supports a separator string, removing empty lines, removing leading
whitespaces, grouping, joining paragraphs and can be used in pipes.


## Background

When one googles how to join lines in e.g. Bash, then you might find [solutions like shown here](https://www.baeldung.com/linux/join-multiple-lines).
One of these solutions is a Posix commandline tool called `paste`, which already has a misleading name and uses in the
short description also the word "merge", which again is misleading in my opinion. So it was time to create something
that makes more sense.


## Building

    make


## Usage

    concat [-vhplwne] [-s <sep>] [-g <num>] [-S <sep>] [file]

If a file is given, `concat` reads it and ignores stdin. Without a file, or with `-` as file, it reads from stdin.


## Options

    -p        concat lines per paragraph, empty lines are kept
    -s <sep>  optional separator string
    -g <num>  add group separator string after <num> of lines
    -S <sep>  optional group separator string (default is newline), used with -g and -p
    -e        interpret some few escape sequences (\\,\t,\n)
    -l        remove empty lines
    -w        remove leading whitespaces
    -n        do not output the trailing newline
    -v        print version info
    -h        print help text


## Examples

### Simple Concatenation

    $ cat file
    a
    b
    c
    $ concat file
    abc
    $ echo -e "a\nb\nc" | concat
    abc

### Concatenation With Separator With `-s`

    $ cat file
    a
    b
    c
    $ concat -s ',' file
    a,b,c
    $ cat file | tr '\n' ','
    a,b,c,
    $ concat -e -s '\t' file
    a    b    c
    $ concat -s ' - ' file
    a - b - c

Notice how `tr` would replace also the last newline with a comma, which sometimes is not what you want, e.g. when in CSV
files the last comma would create a new empty column.

### Concatenation And Removing Empty Lines With `-l`

    $ cat file
    a
    
    b
    
    c
    $ concat -s ';' file
    a;;b;;c
    $ concat -s ';' -l file
    a;b;c

### Concatenation And Removing Leading Whitespaces With `-w`

    $ cat file
    a
      b
        c
    $ concat -s ':' file
    a:  b:    c
    $ concat -s ':' -w file
    a:b:c

### Concatenate A Given Number Of Lines With `-g` and `-S`

    $ cat file
    a
    b
    c
    a
    b
    c
    $ concat file
    abcabc
    $ concat -g 3 file
    abc
    abc
    $ concat -e -g 3 -S '\n---\n' file
    abc
    ---
    abc

### Concatenate Paragraphs With `-p`

    $ cat file
    first paragraph
    goes on here

    second one
    $ concat -p -s ' ' file
    first paragraph goes on here

    second one
    $ concat -p -l -s ' ' file
    first paragraph goes on here
    second one
    $ concat -p -l -s ' ' -e -S '\n---\n' file
    first paragraph goes on here
    ---
    second one

A paragraph ends at an empty line. Empty lines are kept, use `-l` to remove them. Lines containing only spaces or tabs
do not end a paragraph, unless `-w` is given. `-S` replaces the line break that ends a paragraph. `-p` cannot be
combined with `-g`.
