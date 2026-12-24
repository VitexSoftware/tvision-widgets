# Work notes

Redmine (redmine-vitex): #387 umbrella, #388 stage 1.

## State (2026-12-24)

- Stage 1 (0.1): widgets, tests, gallery, translations, install rules, debian/.
- Published at github.com/VitexSoftware/tvision-widgets, Jenkins testing job.
- Not verified: Debian packages on other distros (incl. forky), Linux console,
  SSH, manual mouse testing.

- 0.2.0: EditableComboBox without custom text reverts
  typed text on Enter and on focus loss.
- Stage 2: abraflexi-tui migrated on its branch `tvision-widgets` (local, not
  pushed); checked against a fake CLI only, not against flexibee-dev.
- Library gaps found by the migration: ListView has no horizontal scrollbar or
  header row, Theme has no dialog palette. abraflexi-tui therefore keeps
  SimpleListViewer, WindowColors and AppButton.

## Next

- abraflexi-tui cannot build in
  Jenkins before 0.2 is in the apt repository.
- Test abraflexi-tui against flexibee-dev spoje_net_s_r_o_ (never production).
- Stage 3: ishtaria-admin, multiflexi-tui, mcprack-tui.
- Stage 4: more widgets. Stage 5: Qt Designer .ui loader.
