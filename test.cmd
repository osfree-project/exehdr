/* */
parse arg dir                    /* take directory path as argument   */
if dir=' ' then
   do
   say 'directory argument required'
   return
   end

/* searchdir = dir"\*.dll" */
rc = SysFileTree(dir, dllfiles, "FSO")



do i = 1 to dllfiles.0 by 1
  say "******************  "dllfiles.i
  /* 'd:\Toolkit\bin\exehdr.exe ' dllfiles.i */
  'exehdr.exe -v  ' dllfiles.i
  end