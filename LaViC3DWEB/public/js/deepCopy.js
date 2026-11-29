// deepCopy.js

function deepCopy(obj, hash = new WeakMap()) {
    if (obj === null || typeof obj !== 'object') {
        return obj;
    }

    if (hash.has(obj)) {
        return hash.get(obj);
    }

    let newObj = obj instanceof Array ? [] : {};

    hash.set(obj, newObj);

    for (let key in obj) {
        if (Object.prototype.hasOwnProperty.call(obj, key)) {
            newObj[key] = deepCopy(obj[key], hash);
        }
    }

    return newObj;
}

export default deepCopy;