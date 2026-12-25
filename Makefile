CXX = g++
CXXFLAGS = -g3 -Wall -fmessage-length=0
OBJS = util.o game.o logic.o
LIBS = -lfreeglut -lopengl32 -lglu32 -lgdi32 -lfreeimage
TARGET = game.exe

$(TARGET): $(OBJS)
	$(CXX) -o $(TARGET) $(OBJS) $(LIBS)

all: $(TARGET)

clean:
	rm -f $(OBJS) $(TARGET)