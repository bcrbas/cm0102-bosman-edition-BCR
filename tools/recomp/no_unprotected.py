"""Rule option "No unprotected contracts" (0.8.6, src/recomp_rt/win/no_unprotected.c): the text about the regulations.

With the option on, two tests of the original go the way that writes no regulation text:
- 0x4df3c7 in the Offer Contract screen build 0x4deac0: `cmp byte ptr [0xae233c], 1; jne 0x4df42c` skips the "Rules"
  button (command 0x31, the link to the regulations information screen 0x77b700) when the regulations are not in force.
  With the option on it skips the button always.
- 0x87d0fb in the player screen 0x87cd90: after `cmp dx, ax` (year of the date 0xae2330 against the year of the
  contract's start), `jb 0x87d10b` writes the start date. The other paths write "Signed before new transfer system came
  into force" (0xa866e8) or "N/A". With the option on, the date is always written."""

INSNS = {
    0x4DF3C7: ("jne 0x4df42c", "if ((uint32_t)!cc_e(F) | rt_no_regulation_text(0x4df3c7)) goto L_4df42c;"),
    0x87D0FB: ("jb 0x87d10b", "if ((uint32_t)cc_b(F) | rt_no_regulation_text(0x87d0fb)) goto L_87d10b;"),
}
