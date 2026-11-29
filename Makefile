CC = cc
CFLAGS = -Wall -Wextra -Werror
SRCS = src/traceroute.c src/utils.c src/parse.c src/probe_handler.c src/icmp.c src/udp.c
OBJS = $(SRCS:.c=.o)
TARGET = traceroute

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS)

fclean: clean
	rm -f $(TARGET)

re: fclean all

.PHONY: all clean fclean re