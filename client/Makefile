NAME = vpn-client
CXX = c++
CXXFLAGS = -Wall -Wextra -Werror -I./includes
SRCDIR = src
OBJDIR = obj

SRCS = main.cpp \
       $(SRCDIR)/LanClient.cpp ${SRCDIR}/TunInterface.cpp

OBJS = $(SRCS:$(SRCDIR)/%.cpp=$(OBJDIR)/%.o)

all: $(NAME)

$(NAME): $(OBJS)
	$(CXX) $(CXXFLAGS) $(OBJS) -o $(NAME)

$(OBJDIR)/%.o: $(SRCDIR)/%.cpp
	@mkdir -p $(OBJDIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -rf $(OBJDIR)

fclean: clean
	rm -f $(NAME)

re: fclean all
