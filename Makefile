CC = gcc
CFLAGS = -g3
TARGET1 = user
TARGET2 = oss

OBJS1 = user.o
OBJS2 = oss.o

all:	$(TARGET1) $(TARGET2)

$(TARGET1):	$(OBJS1)
	$(CC) $(CFLAGS) -o $(TARGET1) $(OBJS1)

$(TARGET2):	$(OBJS2)
	$(CC) $(CFLAGS) -o $(TARGET2) $(OBJS2)

$(OBJS1):	user.c support.h
	$(CC) $(CFLAGS) -c $(TARGET1).c 

$(OBJS2):	oss.c support.h
	$(CC) $(CFLAGS) -c $(TARGET2).c 

.PHONY:	clean
clean: 
	/bin/rm -f *.o $(TARGET1) $(TARGET2)
