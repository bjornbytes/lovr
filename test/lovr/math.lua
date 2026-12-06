group('math', function()
  group('Curve', function()
    test(':slice', function()
      local points = {
        vec3(0, 0, 0),
        vec3(0, 1, 0),
        vec3(1, 2, 0),
        vec3(2, 1, 0),
        vec3(2, 0, 0)
      }

      curve = lovr.math.newCurve(points)
      slice = curve:slice(0, 1)
      for i = 1, #points do
        expect(curve:getPoint(i)).to.equal(slice:getPoint(i))
      end
    end)
  end)

  group('Mat4', function()
    test(':set', function()
      local position = vector(1, 2, 3)
      local rotation = quaternion(1.2, 1, 0, 0)
      local scale = vector(1.5, 2.5, 3.5)
      local matrix = lovr.math.newMat4()

      matrix:set(position, scale, rotation)
      expect(matrix:unpack()).to.approximately.equal(1, 2, 3, 1.5, 2.5, 3.5, 1.2, 1, 0, 0)

      matrix:set(position, scale)
      expect(matrix:unpack()).to.approximately.equal(1, 2, 3, 1.5, 2.5, 3.5, 0, 0, 0, 0)

      matrix:set(position, 1.5, 2.5, 3.5)
      expect(matrix:unpack()).to.approximately.equal(1, 2, 3, 1.5, 2.5, 3.5, 0, 0, 0, 0)

      matrix:set(position, rotation)
      expect(matrix:unpack()).to.approximately.equal(1, 2, 3, 1, 1, 1, 1.2, 1, 0, 0)

      matrix:set(position, 1.2, 1, 0, 0)
      expect(matrix:unpack()).to.approximately.equal(1, 2, 3, 1, 1, 1, 1.2, 1, 0, 0)

      matrix:set(position, { rotation:unpack() })
      expect(matrix:unpack()).to.approximately.equal(1, 2, 3, 1, 1, 1, 1.2, 1, 0, 0)
    end)

    group(':mul', function()
      test('Mat4', function()
        local a = lovr.math.newMat4():perspective(math.rad(80), 1440 / 900, .01, 0)
        local b = lovr.math.newMat4(vector(0, 1.7, 0), quaternion.pack(0, 0, 0, 1)):invert()
        local r = {
          0.74484598636627, 0, 0, 0,
          0, -1.1917536258698, 0, 0,
          0, 0, 0, -1,
          0, 2.0259811878204, 0.0099999997764826, 0
        }
        expect({ (a * b):unpack(true) }).to.approximately.equal(r)
        expect({ (a * b):unpack(true) }).to.approximately.equal(r)
        expect({ (a:mul(b)):unpack(true) }).to.approximately.equal(r)
      end)

      test('vector', function()
        v = vector(1, 2, 3)
        array = setmetatable({ 1, 2, 3 }, {})
        keyval = setmetatable({ x = 1, y = 2, z = 3 }, {})

        matrix = lovr.math.newMat4(vector(0, 2, 0), quaternion(0, 0, 0, 1))

        expect(matrix * array).to.equal({ 1, 4, 3 })
        expect(matrix:mul(array)).to.equal({ 1, 4, 3 })
        expect(matrix * v).to.equal(vector(1, 4, 3))
        expect(matrix:mul(v)).to.equal(vector(1, 4, 3))
        expect(matrix * keyval).to.equal({ x = 1, y = 4, z = 3 })
        expect(matrix:mul(keyval)).to.equal({ x = 1, y = 4, z = 3 })

        expect(getmetatable(matrix * array)).to.be(getmetatable(array))
        expect(getmetatable(matrix * keyval)).to.be(getmetatable(keyval))
        expect(getmetatable(matrix * v)).to.be(getmetatable(v))
      end)
    end)

    test(':setPosition', function()
      matrix = lovr.math.newMat4():setPosition(1, 2, 3)
      expect(matrix:unpack()).to.approximately.equal(1,2,3, 1,1,1, 0,0,0,0)
      matrix:setPosition(vector(3, 4, 5))
      expect(matrix:unpack()).to.approximately.equal(3,4,5, 1,1,1, 0,0,0,0)
    end)

    test(':getOrientation', function()
      matrix = lovr.math.newMat4():target({ 0, 1, -1 }, { 0, 1.7, 0 })
      expect(matrix:getOrientation()).to.approximately.equal(3.1415, 0, 0.9537, -0.3006)
    end)

    test(':setOrientation', function()
      matrix = lovr.math.newMat4():setOrientation(1, 0, 1, 0)
      expect(matrix:unpack()).to.approximately.equal(0,0,0, 1,1,1, 1,0,1,0)
      matrix:setScale(2)
      matrix:setOrientation(quaternion(2, 1, 0, 0))
      expect(matrix:unpack()).to.approximately.equal(0,0,0, 2,2,2, 2,1,0,0)
    end)

    test(':setScale', function()
      matrix = lovr.math.newMat4():setScale(1.5, 2.5, 3.5)
      expect(matrix:unpack()).to.equal(0,0,0, 1.5,2.5,3.5, 0,0,0,0)
      matrix:setScale(vector(3.5, 4.5, 5.5))
      expect(matrix:unpack()).to.equal(0,0,0, 3.5,4.5,5.5, 0,0,0,0)
    end)

    test(':setPose', function()
      matrix = lovr.math.newMat4():setPose(7,8,9, 1,0,0,1)
      expect(matrix:unpack()).to.approximately.equal(7,8,9, 1,1,1, 1,0,0,1)
      matrix:setScale(2)
      matrix:setPose(vector(2, 5, 7), quaternion(3, 1, 0, 0))
      expect(matrix:unpack()).to.approximately.equal(2,5,7, 2,2,2, 3,1,0,0)
    end)
  end)

  test('random', function()
    lovr.math.setRandomSeed(7)
    local a = lovr.math.random()
    local b = lovr.math.random()

    lovr.math.setRandomSeed(7)
    expect(lovr.math.random()).to.equal(a)
    expect(lovr.math.random()).to.equal(b)
  end)

  test('randomNormal', function()
    lovr.math.setRandomSeed(7)
    local a = lovr.math.randomNormal()
    local b = lovr.math.randomNormal()

    lovr.math.setRandomSeed(7)
    expect(lovr.math.randomNormal()).to.equal(a)
    expect(lovr.math.randomNormal()).to.equal(b)
  end)

  group('quaternion', function()
    test('angleaxis', function()
      expect(quaternion(1.2, 1, 0, 0):unpack()).to.approximately.equal(.564642, 0, 0, 0.825336)
      expect(quaternion(1.2, 0, 0, 0):unpack()).to.approximately.equal(0, 0, 0, 1)
    end)
  end)

  test('gammaToLinear', function()
    expect(function() lovr.math.gammaToLinear() end).to.fail()
    expect(lovr.math.gammaToLinear(.5, .5, .5)).to.approximately.equal(.214, .214, .214)
    expect(lovr.math.gammaToLinear(.5, .5, .5, .5)).to.approximately.equal(.214, .214, .214, .5)
    expect(lovr.math.gammaToLinear(.5, .5, .5, .5, 7)).to.approximately.equal(.214, .214, .214, .5)
    expect(lovr.math.gammaToLinear({ .5, .5, .5, .5 })).to.approximately.equal(.214, .214, .214, .5)
    expect(lovr.math.gammaToLinear({ .5, .5, .5 })).to.approximately.equal(.214, .214, .214)
    expect(lovr.math.gammaToLinear(vector(.5, .5, .5))).to.approximately.equal(.214, .214, .214)
    expect(lovr.math.gammaToLinear(.5)).to.approximately.equal(.214)
  end)

  test('linearToGamma', function()
    expect(function() lovr.math.linearToGamma() end).to.fail()
    expect(lovr.math.linearToGamma(.5, .5, .5)).to.approximately.equal(.735, .735, .735)
    expect(lovr.math.linearToGamma(.5, .5, .5, .5)).to.approximately.equal(.735, .735, .735, .5)
    expect(lovr.math.linearToGamma(.5, .5, .5, .5, 7)).to.approximately.equal(.735, .735, .735, .5)
    expect(lovr.math.linearToGamma({ .5, .5, .5, .5 })).to.approximately.equal(.735, .735, .735, .5)
    expect(lovr.math.linearToGamma({ .5, .5, .5 })).to.approximately.equal(.735, .735, .735)
    expect(lovr.math.linearToGamma(vector(.5, .5, .5))).to.approximately.equal(.735, .735, .735)
    expect(lovr.math.linearToGamma(.5)).to.approximately.equal(.735)
  end)

  group('vector', function()
    test(':lerp', function()
      -- simple case
      local a = vector(5, 3, 8)
      local b = vector(7, 2, 0)

      expect(a:lerp(b, 0)).to.equal(a)
      expect(a:lerp(b, 0.5)).to.equal(vector(6, 2.5, 4))
      expect(a:lerp(b, 1)).to.equal(b)

      -- exactness (lerp(0) == a, lerp(1) == b)
      local exactA = vector(1.2, 3.45, 5.6)
      local exactB = vector(4.5, 0.45, 3.3)

      expect(exactA:lerp(exactB, 0)).to.equal(exactA)
      expect(exactA:lerp(exactB, 1)).to.equal(exactB)

      -- monotonicity (lerp(t0) >= lerp(t1) if t0 >= t1)
      local monoA = vector(41808, 0, 0)
      local monoB = vector(3598, 0, 0)
      local monoT0 = 0.9
      local monoT1 = monoT0 - 1e-16
      expect(monoT0 > monoT1).to.be.truthy()

      expect(monoA:lerp(monoB, monoT0).x >= monoA:lerp(monoB, monoT1).x).to.be.truthy()
    end)
  end)
end)
