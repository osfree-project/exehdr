/* */
parse arg dir                    /* take directory path as argument   */
if dir=' ' then
   do
   say 'directory argument required'
   return
   end

/* searchdir = dir"\bv*.dll" */
rc = SysFileTree(dir, dllfiles, "FSO")



do i = 1 to dllfiles.0 by 1
  say "******************  "dllfiles.i
  'exehdr.exe ' dllfiles.i
  end