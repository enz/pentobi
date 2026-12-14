Contributing to Pentobi
=======================

Source Code Contributions and Bug Reports
-----------------------------------------

Pentobi is mainly in maintenance mode. There are no plans to add more
platforms, game variants or features or to improve the playing strength of
its engine.

Bugs can be reported at the
[issue tracker](https://github.com/enz/pentobi/issues) at GitHub.

Translations
------------

Translations can be contributed at
[Transifex](https://app.transifex.com/markus-enzenberger/pentobi/).

Use of AI Tools
---------------

The use of AI tools is permitted, provided that their use is disclosed using
`Generated-by:` or `Assisted-by:` commit message trailers.
All contributions must be submitted by a human contributor who takes
responsibility for their content.
AI-generated code must be thoroughly reviewed by the contributor before
submission. Human review of AI-generated translations is strongly encouraged.

Donate
------

If you like this app, you can
[buy me a coffee](https://buymeacoffee.com/enzenb).

Source Code Overview
--------------------

Pentobi's Blokus engine is based on classical Monte Carlo tree search, which
has no longer been state of the art since the introduction of the AlphaZero
algorithm in 2017. Nevertheless, as of 2026, it remains a strong engine that
can provide a challenging opponent even for advanced players or serve as a
benchmark for other engine developers. In some of the supported game variants,
it is still the strongest engine existing (or even the only one).

The board game modules contain code that is not specific to Blokus and
could be reused for other board games.

* __[libboardgame_base](libboardgame_base)__
  General utilities and functionality for board games
* __[libboardgame_gtp](libboardgame_gtp)__
  Implementation of the [Go Text Protocol](https://en.wikipedia.org/wiki/Go_Text_Protocol) (GTP)
* __[libboardgame_test](libboardgame_test)__
  Functionality for unit tests
* __[libboardgame_mcts](libboardgame_mcts)__
  Abstract Monte Carlo tree search

The engine modules contain code that is specific to Blokus and the
computer player used in Pentobi.

* __[libpentobi_base](libpentobi_base)__
  General Blokus-specific functionality. The board implementation is
  optimized for fast move generation needed in MCTS. For a definition
  of the game file format, see [Pentobi-SGF](libpentobi_base/Pentobi-SGF.md)
* __[libpentobi_gtp](libpentobi_gtp)__
  General Blokus-specific GTP interface based on libboardgame_gtp and
  libpentobi_base.
* __[libpentobi_mcts](libpentobi_mcts)__
  Main Blokus computer player used in Pentobi based on libboardgame_mcts
* __[opening_books](opening_books)__
  Opening moves in SGF format used by libpentobi_mcts for fast move
  generation without search in early positions
* __[learn_tool](learn_tool)__
  Tool for learning the move priors used in libpentobi_mcts
* __[pentobi_gtp](pentobi_gtp)__
  GTP interface to the player in libpentobi_mcts.
  See [Pentobi-GTP](pentobi_gtp/Pentobi-GTP.md) for more information.
* __[twogtp](twogtp)__
  Tool for playing Blokus games between two GTP engines (only supported
  on Unix)

The GUI module implements the user interface with [Qt](https://www.qt.io/)
(QtQuick Controls).

* __[pentobi](pentobi)__
  Main program that provides a GUI for the player in libpentobi_mcts
