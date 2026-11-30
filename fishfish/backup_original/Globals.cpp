#include "Globals.h"
#include <stdio.h>

Texture2D tex[7][2] = { 0 };//储存图片的数组

void LoadTextures() {
	char buf[100];//临时储存图片路径的数组
	int dex = 1;
	for (int i = 0; i < 7; i++) {
		for (int j = 0; j < 2; j++) {
			sprintf_s(buf, 100, "RESOURCE/%d.png", dex++);//格式化字符串，储存图片路径，类似填空题
			tex[i][j] = LoadTexture(buf);//调用函数加载图片
		}
	}
}
