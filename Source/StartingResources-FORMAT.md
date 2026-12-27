Starting resources in map setup
===============================

The offline setup adds native edit control 505 and label 506. The enhanced canvas exposes the same control through its Starting resources (all) field. The field starts at 5000 and accepts one to four digits (0-9999). Empty input is invalid. The native launch wrapper writes the amount to the 16-bit Resources field at 0x6127c8 + slot*42 for each supported nonzero player slot, before native game initialization. It applies to all original and community map categories. No map files are edited. Cancel does not commit.

Custom setup message 0x8136 validates the edit and returns -1 outside active setup, -2 for invalid input, or the numeric amount. The enhanced field supports typing digits, click-to-replace, Backspace and Enter/Escape to leave the field. The modal screen routes keyboard and mouse input directly to its controls. Its value remains selected while browsing maps and categories in the same setup session.
