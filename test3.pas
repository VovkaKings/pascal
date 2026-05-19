function max(a: integer): integer;
begin
   if a > 0 then max := a else max := 0
end;
begin
   x := -5;
   y := max(x);
   write(y)
end.