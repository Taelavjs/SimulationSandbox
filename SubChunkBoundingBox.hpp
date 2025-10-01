#ifndef SUBCHUNKBOUNDINGBOX
#define SUBCHUNKBOUNDINGBOX

class chunkBoundingBox {
public:
	chunkBoundingBox();
	void expand(int x, int y);

	void reset();

	const int& getMinX() const;
	const int& getMinY() const;
	const int& getMaxX() const;
	const int& getMaxY() const;
	const int& getrMinX() const;
	const int& getrMinY() const;
	const int& getrMaxX() const;
	const int& getrMaxY() const;
	const bool& getIsDirty() const;
	const void clearDirty() {
		isDirty = false;
	};

private:
	void resetWorkingRect();
	bool isDirty;
	int minX, minY, maxX, maxY;
	int wminX, wminY, wmaxX, wmaxY;
	int rminX, rminY, rmaxX, rmaxY;
};

#endif