# gayfetch
the gayest tiny system info thingy i made out of boredom

# compiling
do these commands in order
```
$ make # for js making the binary
```
you can do this with doas or sudo ill add doas here
```
$ doas make install
```

for a static musl binary (no libc drama):
```
$ make musl
```
or with clang + lld:
```
$ make musl-clang
```
for a normal static binary with whatever cc you use:
```
$ make static
```

# usage
```
gayfetch -h
```
