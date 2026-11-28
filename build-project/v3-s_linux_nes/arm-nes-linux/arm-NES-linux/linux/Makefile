# # CC = arm-linux-gnueabihf-gcc
# TARBALL = InfoNES08J

# ROOT = /home/ubt/桌面/NewDL_Licheepi_zero/buildroot-2019.08/output

# CC = $(ROOT)/host/bin/arm-linux-gnueabihf-gcc
# CFLAGS += -I $(ROOT)/staging/usr/include
# LDFLAGS += -L $(ROOT)/staging/usr/lib

# CFLAGS += -I $(ROOT)/staging/usr/include/alsa


# # InfoNES
# .CFILES =	./../K6502.cpp \
# 		./../InfoNES.cpp \
# 		./../InfoNES_Mapper.cpp \
# 		./../InfoNES_pAPU.cpp \
# 		./InfoNES_System_Linux.cpp joypad_input.cpp\
# 		./../drv_display/drv_display.c

# .OFILES	=	$(.CFILES:.cpp=.o)

# CCFLAGS =  -O2 -fsigned-char 

# LDFILGS = -lstdc++		# gcc3.x.x

# all: InfoNES

# InfoNES: $(.OFILES)
# 	$(CC) $(INCLUDES) -o $@ $(.OFILES) $(LDFILGS) -lm -lpthread 
# # -lz -lasound
# .cpp.o:
# 	$(CC) $(INCLUDES) -c $(CCFLAGS) $*.cpp  -o $@

# clean:
# 	rm -f $(.OFILES) ../*~ ../*/*~ core

# cleanall:
# 	rm -f $(.OFILES) ../*~ ../*/*~ core InfoNES

# release: clean all

# tar:
# 	( cd ..; \
# 	tar cvf $(TARBALL).tar ./*; \
# 	gzip $(TARBALL).tar \
# 	)

# install:
# 	install ./InfoNES /usr/local/bin

# ========================
# 交叉编译工具链配置
# ========================
TARBALL = InfoNES08J

ROOT = /home/ubt/桌面/NewDL_Licheepi_zero/buildroot-2019.08/output

CC  = $(ROOT)/host/bin/arm-linux-gnueabihf-gcc
CXX = $(ROOT)/host/bin/arm-linux-gnueabihf-g++

# 编译选项
CFLAGS   += -I$(ROOT)/staging/usr/include
CFLAGS   += -I$(ROOT)/staging/usr/include/alsa
CFLAGS   += -O2 -fsigned-char

LDFLAGS  += -L$(ROOT)/staging/usr/lib
LIBS      = -lstdc++ -lm -lpthread

# ========================
# 源文件列表（分开 C 和 C++）
# ========================
CPP_SOURCES = \
	./../K6502.cpp \
	./../InfoNES.cpp \
	./../InfoNES_Mapper.cpp \
	./../InfoNES_pAPU.cpp \
	./InfoNES_System_Linux.cpp \
	joypad_input.cpp

C_SOURCES = \
	./../drv_display/drv_display.c

# 生成对应的 .o 文件
CPP_OBJS = $(CPP_SOURCES:.cpp=.o)
C_OBJS   = $(C_SOURCES:.c=.o)
OBJS     = $(CPP_OBJS) $(C_OBJS)

# ========================
# 默认目标
# ========================
all: InfoNES

# ========================
# 链接规则
# ========================
InfoNES: $(OBJS)
	$(CXX) -o $@ $^ $(LDFLAGS) $(LIBS)

# ========================
# 编译规则：C++ 文件
# ========================
%.o: %.cpp
	$(CXX) $(CFLAGS) -c $< -o $@

# ========================
# 编译规则：C 文件
# ========================
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# ========================
# 清理规则
# ========================
clean:
	rm -f $(OBJS) ../*~ ../*/*~ core

cleanall: clean
	rm -f InfoNES

release: clean all

# ========================
# 打包
# ========================
tar:
	( cd ..; \
	  tar cvf $(TARBALL).tar ./*; \
	  gzip $(TARBALL).tar \
	)

# ========================
# 安装
# ========================
install:
	install ./InfoNES /usr/local/bin