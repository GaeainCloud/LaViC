package com.gaea.service.model;

import com.gaea.model.pojo.IconType;

import java.util.List;

/**
 * The interface Icon type service.
 */
public interface IconTypeService {

    /**
     * Gets icon type list.
     *
     * @return the icon type list
     */
    List<IconType> getIconTypeList();

    /**
     * Add icon type icon type.
     *
     * @param iconType the icon type
     * @return the icon type
     */
    IconType addIconType(IconType iconType);

    /**
     * Delete icon type boolean.
     *
     * @param iconTypeId the icon type id
     * @return the boolean
     */
    boolean deleteIconType(String iconTypeId);

}
