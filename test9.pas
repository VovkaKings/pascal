function max(a: integer): integer;
begin
   if a > 0 then max := a else max := 0
end;
begin
   x := 10;
   y := max(x - 5);
   write(y)
end.