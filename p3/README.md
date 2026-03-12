#Weiqian Wen:
I have an idea for Creativity.trigger. What I'm thinking is that we will set a maximum amount of users that we can handle, 
and before each INSERT INTO USER, we will check if we excedded this amount. If so, we terminate the insert.