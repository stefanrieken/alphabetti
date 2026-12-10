# libalphabetti
This is a tokenizer library for Pasta language implementations.

While Pasta syntax is easy to parse, the number of different experimental
implementations justifies a reusable tokenizer.

The tokenizer just flatly parses one token at the time; things like matching
brackets, counting arguments and tracking semantics requires a secondary parse
layer. The `test` example target provides a parser which does do a bit of
syntax-level analysis.

## Adoption status
**Pasta / Tricolore** was quickly converted to using this library, untangling
its parse function at the apparent cost of some 50 extra lines of code overall.
However, before committing (to) this implementation, I still have to work out
how to properly build and link a Raspberry Pico library.

The approach taken in **Parsta** is deviantly close to libalphabetti's. Parsta
stores tokens in what it calls a "parse stack" before it outputs assembly code.

For a change this namesake step is not required to calculate jumps, which
Parsta can relegate to assembler labels. Instead its main raison d'etre is to
prioritize the evaluation of subexpressions over that of direct arguments, to
spare registers.

It does not seem unreasonable to try and let Parsta fill its 'parse stack' with
tokens and types from libalphabetti.
