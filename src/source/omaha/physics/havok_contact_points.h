#pragma once
#ifndef __HAVOK_CONTACT_POINTS_H__
#define __HAVOK_CONTACT_POINTS_H__

/* ---------- definitions */

class c_havok_contact_point
{
public:
    void set_impact_datum_index(long index);

private:
    unsigned char m_data[80];
};

class c_havok_contact_point_iterator
{
public:
    c_havok_contact_point_iterator(long object_index, bool include_inactive);
    void next(void);
    bool valid(void);
    c_havok_contact_point * get_contact_point(void);

private:
    unsigned char m_data[16];
};

/* ---------- prototypes */

extern long havok_object_contact_point_count(long object_index);

#endif // __HAVOK_CONTACT_POINTS_H__
